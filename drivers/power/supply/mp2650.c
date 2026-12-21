// SPDX-License-Identifier: GPL-2.0-only
/*
 * Charger driver for Monolithic Power Systems MP2650 2-4 cell buck-boost
 * battery charger.
 *
 * Probe is strictly read-only: it preserves the existing OTP/bootloader
 * charger configuration and issues zero I2C register writes.  Register
 * writes occur only on explicit power_supply property writes to
 * INPUT_CURRENT_LIMIT (REG00h), CONSTANT_CHARGE_CURRENT (REG02h), and
 * CONSTANT_CHARGE_VOLTAGE (REG04h), clamped to the audited datasheet
 * limits.
 *
 * REG14h (Fault Register) is intentionally never read because MPS charger
 * fault registers are latched/clear-on-read; reading it during probe or
 * polling would destroy historical fault flags before diagnostics read
 * them.
 */

#include <linux/bitfield.h>
#include <linux/bits.h>
#include <linux/cleanup.h>
#include <linux/i2c.h>
#include <linux/minmax.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/power_supply.h>
#include <linux/sysfs.h>

#define MP2650_REG_IIN_LIM1		0x00	/* 50 mA / LSB, 0..5 A */
#define MP2650_IIN_LIM1_MASK		GENMASK(6, 0)
#define MP2650_IIN_LIM1_MIN_UA		0
#define MP2650_IIN_LIM1_MAX_UA		5000000
#define MP2650_IIN_LIM1_STEP_UA		50000

#define MP2650_REG_VIN_LIM		0x01	/* 100 mV / LSB */
#define MP2650_VIN_LIM_STEP_UV		100000

#define MP2650_REG_ICHG			0x02	/* 50 mA / LSB, 0..5 A */
#define MP2650_ICHG_MASK		GENMASK(6, 0)
#define MP2650_ICHG_MIN_UA		0
#define MP2650_ICHG_MAX_UA		5000000
#define MP2650_ICHG_STEP_UA		50000

#define MP2650_REG_IPRE_ITERM		0x03
#define MP2650_IPRE_MASK		GENMASK(7, 4)
#define MP2650_IPRE_MIN_CODE		4
#define MP2650_IPRE_MIN_UA		180000
#define MP2650_IPRE_STEP_UA		60000
#define MP2650_ITERM_MASK		GENMASK(3, 0)
#define MP2650_ITERM_STEP_UA		100000

#define MP2650_REG_VBATT_REG		0x04
#define MP2650_VBATT_REG_MASK		GENMASK(6, 1)
#define MP2650_VBATT_CELL_MIN_UV	3712500
#define MP2650_VBATT_CELL_MAX_UV	4500000
#define MP2650_VBATT_CELL_STEP_UV	12500

#define MP2650_REG_CELL_CFG		0x07
#define MP2650_BAT_NUM_MASK		GENMASK(7, 6)

#define MP2650_REG_CFG0			0x08
#define MP2650_CFG0_OTG_EN		BIT(5)

#define MP2650_REG_STATUS		0x13
#define MP2650_STATUS_VIN_PG		BIT(1)
#define MP2650_STATUS_CHG_MASK		GENMASK(3, 2)
#define MP2650_CHG_NOT_CHARGING		0
#define MP2650_CHG_PRE_CHARGE		1
#define MP2650_CHG_FAST_CHARGE		2
#define MP2650_CHG_TERMINATION		3

/* REG14h (FAULT) intentionally skipped: latched/clear-on-read. */
#define MP2650_REG_REV			0x15
#define MP2650_REG_VBAT_ADC		0x16	/* 12.5 mV / LSB */
#define MP2650_REG_VSYS_ADC		0x18	/* 12.5 mV / LSB */
#define MP2650_REG_ICHG_ADC		0x1a	/* 12.5 mA / LSB */
#define MP2650_REG_VIN_ADC		0x1c	/* 25.0 mV / LSB */
#define MP2650_REG_IIN_ADC		0x1e	/* 6.25 mA / LSB */
#define MP2650_REG_PSYS_ADC		0x26	/* 125 mW / LSB */
#define MP2650_REG_IDSG_ADC		0x28	/* 12.5 mA / LSB */

struct mp2650 {
	struct i2c_client *client;
	struct power_supply *psy;
	struct mutex lock;	/* Serializes read-modify-write register updates */
	u8 cells;
};

static int mp2650_read_byte(struct mp2650 *mp, u8 reg, u8 *val)
{
	int ret = i2c_smbus_read_byte_data(mp->client, reg);

	if (ret < 0)
		return ret;
	*val = ret;
	return 0;
}

static int mp2650_update_bits(struct mp2650 *mp, u8 reg, u8 mask, u8 val,
			      bool *changed)
{
	u8 old, new;
	int ret;

	guard(mutex)(&mp->lock);

	ret = mp2650_read_byte(mp, reg, &old);
	if (ret)
		return ret;

	new = (old & ~mask) | (val & mask);
	if (new == old) {
		*changed = false;
		return 0;
	}

	ret = i2c_smbus_write_byte_data(mp->client, reg, new);
	if (ret)
		return ret;

	*changed = true;
	return 0;
}

static int mp2650_read_adc(struct mp2650 *mp, u8 reg, u32 step_u, int *val)
{
	int raw = i2c_smbus_read_word_data(mp->client, reg);

	if (raw < 0)
		return raw;
	/* 10-bit reading occupies bits [15:6] of the little-endian word. */
	*val = ((u16)raw >> 6) * step_u;
	return 0;
}

static int mp2650_get_status(struct mp2650 *mp, int *val)
{
	u8 st;
	int ret;

	ret = mp2650_read_byte(mp, MP2650_REG_STATUS, &st);
	if (ret)
		return ret;

	switch (FIELD_GET(MP2650_STATUS_CHG_MASK, st)) {
	case MP2650_CHG_PRE_CHARGE:
	case MP2650_CHG_FAST_CHARGE:
		*val = POWER_SUPPLY_STATUS_CHARGING;
		break;
	case MP2650_CHG_TERMINATION:
		*val = POWER_SUPPLY_STATUS_FULL;
		break;
	default:
		*val = (st & MP2650_STATUS_VIN_PG) ?
			POWER_SUPPLY_STATUS_NOT_CHARGING :
			POWER_SUPPLY_STATUS_DISCHARGING;
		break;
	}
	return 0;
}

static int mp2650_get_online(struct mp2650 *mp, int *val)
{
	u8 st, cfg0;
	int ret;

	ret = mp2650_read_byte(mp, MP2650_REG_STATUS, &st);
	if (ret)
		return ret;

	if (!(st & MP2650_STATUS_VIN_PG)) {
		*val = 0;
		return 0;
	}

	ret = mp2650_read_byte(mp, MP2650_REG_CFG0, &cfg0);
	if (ret)
		return ret;

	*val = !(cfg0 & MP2650_CFG0_OTG_EN);
	return 0;
}

static int mp2650_get_charge_type(struct mp2650 *mp, int *val)
{
	u8 st;
	int ret;

	ret = mp2650_read_byte(mp, MP2650_REG_STATUS, &st);
	if (ret)
		return ret;

	switch (FIELD_GET(MP2650_STATUS_CHG_MASK, st)) {
	case MP2650_CHG_PRE_CHARGE:
		*val = POWER_SUPPLY_CHARGE_TYPE_TRICKLE;
		break;
	case MP2650_CHG_FAST_CHARGE:
		*val = POWER_SUPPLY_CHARGE_TYPE_STANDARD;
		break;
	default:
		*val = POWER_SUPPLY_CHARGE_TYPE_NONE;
		break;
	}
	return 0;
}

static int mp2650_get_iin_lim(struct mp2650 *mp, int *val)
{
	u8 regval;
	int ret;

	ret = mp2650_read_byte(mp, MP2650_REG_IIN_LIM1, &regval);
	if (ret)
		return ret;

	*val = FIELD_GET(MP2650_IIN_LIM1_MASK, regval) *
	       MP2650_IIN_LIM1_STEP_UA;
	return 0;
}

static int mp2650_set_iin_lim(struct mp2650 *mp, int val_ua)
{
	int clamped = clamp(val_ua, MP2650_IIN_LIM1_MIN_UA,
			    MP2650_IIN_LIM1_MAX_UA);
	u8 code = clamped / MP2650_IIN_LIM1_STEP_UA;
	bool changed = false;
	int ret;

	ret = mp2650_update_bits(mp, MP2650_REG_IIN_LIM1, MP2650_IIN_LIM1_MASK,
				 FIELD_PREP(MP2650_IIN_LIM1_MASK, code),
				 &changed);
	if (!ret && changed)
		power_supply_changed(mp->psy);
	return ret;
}

static int mp2650_get_ichg(struct mp2650 *mp, int *val)
{
	u8 regval;
	int ret;

	ret = mp2650_read_byte(mp, MP2650_REG_ICHG, &regval);
	if (ret)
		return ret;

	*val = FIELD_GET(MP2650_ICHG_MASK, regval) * MP2650_ICHG_STEP_UA;
	return 0;
}

static int mp2650_set_ichg(struct mp2650 *mp, int val_ua)
{
	int clamped = clamp(val_ua, MP2650_ICHG_MIN_UA, MP2650_ICHG_MAX_UA);
	u8 code = clamped / MP2650_ICHG_STEP_UA;
	bool changed = false;
	int ret;

	ret = mp2650_update_bits(mp, MP2650_REG_ICHG, MP2650_ICHG_MASK,
				 FIELD_PREP(MP2650_ICHG_MASK, code), &changed);
	if (!ret && changed)
		power_supply_changed(mp->psy);
	return ret;
}

static int mp2650_get_vbatt_reg(struct mp2650 *mp, int *val)
{
	u8 regval;
	int cell_uv, ret;

	ret = mp2650_read_byte(mp, MP2650_REG_VBATT_REG, &regval);
	if (ret)
		return ret;

	cell_uv = MP2650_VBATT_CELL_MIN_UV +
		  FIELD_GET(MP2650_VBATT_REG_MASK, regval) *
		  MP2650_VBATT_CELL_STEP_UV;
	*val = cell_uv * mp->cells;
	return 0;
}

static int mp2650_set_vbatt_reg(struct mp2650 *mp, int val_uv)
{
	int min_uv = MP2650_VBATT_CELL_MIN_UV * mp->cells;
	int max_uv = MP2650_VBATT_CELL_MAX_UV * mp->cells;
	int per_cell = clamp(val_uv, min_uv, max_uv) / mp->cells;
	u8 code = (per_cell - MP2650_VBATT_CELL_MIN_UV) /
		  MP2650_VBATT_CELL_STEP_UV;
	bool changed = false;
	int ret;

	ret = mp2650_update_bits(mp, MP2650_REG_VBATT_REG,
				 MP2650_VBATT_REG_MASK,
				 FIELD_PREP(MP2650_VBATT_REG_MASK, code),
				 &changed);
	if (!ret && changed)
		power_supply_changed(mp->psy);
	return ret;
}

static const enum power_supply_property mp2650_props[] = {
	POWER_SUPPLY_PROP_MANUFACTURER,
	POWER_SUPPLY_PROP_MODEL_NAME,
	POWER_SUPPLY_PROP_STATUS,
	POWER_SUPPLY_PROP_PRESENT,
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_CHARGE_TYPE,
	POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT,
	POWER_SUPPLY_PROP_INPUT_VOLTAGE_LIMIT,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT_MAX,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE_MAX,
	POWER_SUPPLY_PROP_PRECHARGE_CURRENT,
	POWER_SUPPLY_PROP_CHARGE_TERM_CURRENT,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_POWER_NOW,
};

static int mp2650_get_property(struct power_supply *psy,
			       enum power_supply_property psp,
			       union power_supply_propval *val)
{
	struct mp2650 *mp = power_supply_get_drvdata(psy);
	u8 regval, code;
	int ret;

	switch (psp) {
	case POWER_SUPPLY_PROP_MANUFACTURER:
		val->strval = "Monolithic Power Systems";
		return 0;
	case POWER_SUPPLY_PROP_MODEL_NAME:
		val->strval = "MP2650";
		return 0;
	case POWER_SUPPLY_PROP_STATUS:
		return mp2650_get_status(mp, &val->intval);
	case POWER_SUPPLY_PROP_PRESENT:
		ret = mp2650_read_byte(mp, MP2650_REG_STATUS, &regval);
		if (!ret)
			val->intval = !!(regval & MP2650_STATUS_VIN_PG);
		return ret;
	case POWER_SUPPLY_PROP_ONLINE:
		return mp2650_get_online(mp, &val->intval);
	case POWER_SUPPLY_PROP_CHARGE_TYPE:
		return mp2650_get_charge_type(mp, &val->intval);
	case POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT:
		return mp2650_get_iin_lim(mp, &val->intval);
	case POWER_SUPPLY_PROP_INPUT_VOLTAGE_LIMIT:
		ret = mp2650_read_byte(mp, MP2650_REG_VIN_LIM, &regval);
		if (!ret)
			val->intval = regval * MP2650_VIN_LIM_STEP_UV;
		return ret;
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT:
		return mp2650_get_ichg(mp, &val->intval);
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT_MAX:
		val->intval = MP2650_ICHG_MAX_UA;
		return 0;
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE:
		return mp2650_get_vbatt_reg(mp, &val->intval);
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE_MAX:
		val->intval = MP2650_VBATT_CELL_MAX_UV * mp->cells;
		return 0;
	case POWER_SUPPLY_PROP_PRECHARGE_CURRENT:
		ret = mp2650_read_byte(mp, MP2650_REG_IPRE_ITERM, &regval);
		if (ret)
			return ret;
		/* Datasheet: codes 0..4 map to 180 mA, then +60 mA / LSB. */
		code = FIELD_GET(MP2650_IPRE_MASK, regval);
		val->intval = code <= MP2650_IPRE_MIN_CODE ?
			MP2650_IPRE_MIN_UA :
			MP2650_IPRE_MIN_UA +
			(code - MP2650_IPRE_MIN_CODE) * MP2650_IPRE_STEP_UA;
		return 0;
	case POWER_SUPPLY_PROP_CHARGE_TERM_CURRENT:
		ret = mp2650_read_byte(mp, MP2650_REG_IPRE_ITERM, &regval);
		if (!ret)
			val->intval = FIELD_GET(MP2650_ITERM_MASK, regval) *
				      MP2650_ITERM_STEP_UA;
		return ret;
	case POWER_SUPPLY_PROP_VOLTAGE_NOW:
		return mp2650_read_adc(mp, MP2650_REG_VIN_ADC, 25000,
				       &val->intval);
	case POWER_SUPPLY_PROP_CURRENT_NOW:
		return mp2650_read_adc(mp, MP2650_REG_IIN_ADC, 6250,
				       &val->intval);
	case POWER_SUPPLY_PROP_POWER_NOW:
		return mp2650_read_adc(mp, MP2650_REG_PSYS_ADC, 125000,
				       &val->intval);
	default:
		return -EINVAL;
	}
}

static int mp2650_set_property(struct power_supply *psy,
			       enum power_supply_property psp,
			       const union power_supply_propval *val)
{
	struct mp2650 *mp = power_supply_get_drvdata(psy);

	switch (psp) {
	case POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT:
		return mp2650_set_iin_lim(mp, val->intval);
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT:
		return mp2650_set_ichg(mp, val->intval);
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE:
		return mp2650_set_vbatt_reg(mp, val->intval);
	default:
		return -EINVAL;
	}
}

static int mp2650_property_is_writeable(struct power_supply *psy,
					enum power_supply_property psp)
{
	switch (psp) {
	case POWER_SUPPLY_PROP_INPUT_CURRENT_LIMIT:
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT:
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE:
		return 1;
	default:
		return 0;
	}
}

#define MP2650_ADC_ATTR(name, reg, step)				\
static ssize_t name##_show(struct device *dev,				\
			   struct device_attribute *attr, char *buf)	\
{									\
	struct mp2650 *mp = dev_get_drvdata(dev);			\
	int val, ret;							\
									\
	ret = mp2650_read_adc(mp, reg, step, &val);			\
	if (ret)							\
		return ret;						\
	return sysfs_emit(buf, "%d\n", val);				\
}									\
static DEVICE_ATTR_RO(name)

#define MP2650_HEX_ATTR(name, reg)					\
static ssize_t name##_show(struct device *dev,				\
			   struct device_attribute *attr, char *buf)	\
{									\
	struct mp2650 *mp = dev_get_drvdata(dev);			\
	u8 val;								\
	int ret;							\
									\
	ret = mp2650_read_byte(mp, reg, &val);				\
	if (ret)							\
		return ret;						\
	return sysfs_emit(buf, "0x%02x\n", val);			\
}									\
static DEVICE_ATTR_RO(name)

MP2650_ADC_ATTR(vbat_uv, MP2650_REG_VBAT_ADC, 12500);
MP2650_ADC_ATTR(vsys_uv, MP2650_REG_VSYS_ADC, 12500);
MP2650_ADC_ATTR(ichg_ua, MP2650_REG_ICHG_ADC, 12500);
MP2650_ADC_ATTR(vin_uv, MP2650_REG_VIN_ADC, 25000);
MP2650_ADC_ATTR(iin_ua, MP2650_REG_IIN_ADC, 6250);
MP2650_ADC_ATTR(psys_uw, MP2650_REG_PSYS_ADC, 125000);
MP2650_ADC_ATTR(idsg_ua, MP2650_REG_IDSG_ADC, 12500);
MP2650_HEX_ATTR(status_reg, MP2650_REG_STATUS);
MP2650_HEX_ATTR(rev_reg, MP2650_REG_REV);

static struct attribute *mp2650_attrs[] = {
	&dev_attr_vbat_uv.attr,
	&dev_attr_vsys_uv.attr,
	&dev_attr_ichg_ua.attr,
	&dev_attr_vin_uv.attr,
	&dev_attr_iin_ua.attr,
	&dev_attr_psys_uw.attr,
	&dev_attr_idsg_ua.attr,
	&dev_attr_status_reg.attr,
	&dev_attr_rev_reg.attr,
	NULL
};
ATTRIBUTE_GROUPS(mp2650);

static const struct power_supply_desc mp2650_desc = {
	.name = "mp2650-charger",
	.type = POWER_SUPPLY_TYPE_USB,
	.properties = mp2650_props,
	.num_properties = ARRAY_SIZE(mp2650_props),
	.get_property = mp2650_get_property,
	.set_property = mp2650_set_property,
	.property_is_writeable = mp2650_property_is_writeable,
};

static u8 mp2650_decode_cells(u8 cell_cfg)
{
	switch (FIELD_GET(MP2650_BAT_NUM_MASK, cell_cfg)) {
	case 0:
		return 2;
	case 1:
		return 3;
	default:
		return 4;
	}
}

static int mp2650_probe(struct i2c_client *client)
{
	struct power_supply_config cfg = {};
	struct mp2650 *mp;
	u8 st, rev, cell_cfg;
	int ret;

	if (!i2c_check_functionality(client->adapter,
				     I2C_FUNC_SMBUS_BYTE_DATA |
				     I2C_FUNC_SMBUS_WORD_DATA))
		return -EOPNOTSUPP;

	mp = devm_kzalloc(&client->dev, sizeof(*mp), GFP_KERNEL);
	if (!mp)
		return -ENOMEM;

	mp->client = client;
	i2c_set_clientdata(client, mp);

	ret = devm_mutex_init(&client->dev, &mp->lock);
	if (ret)
		return ret;

	/* Probe performs strictly read-only checks to preserve defaults. */
	ret = mp2650_read_byte(mp, MP2650_REG_STATUS, &st);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read status register\n");

	ret = mp2650_read_byte(mp, MP2650_REG_REV, &rev);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read revision register\n");

	ret = mp2650_read_byte(mp, MP2650_REG_CELL_CFG, &cell_cfg);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read cell config register\n");

	mp->cells = mp2650_decode_cells(cell_cfg);

	cfg.drv_data = mp;
	cfg.fwnode = dev_fwnode(&client->dev);

	mp->psy = devm_power_supply_register(&client->dev, &mp2650_desc, &cfg);
	if (IS_ERR(mp->psy))
		return dev_err_probe(&client->dev, PTR_ERR(mp->psy),
				     "failed to register power_supply\n");

	dev_info(&client->dev,
		 "MP2650 charger ready (%u-cell status=0x%02x rev=0x%02x; probe read-only, REG14h fault skipped)\n",
		 mp->cells, st, rev);
	return 0;
}

static const struct of_device_id mp2650_of_match[] = {
	{ .compatible = "mps,mp2650" },
	{ }
};
MODULE_DEVICE_TABLE(of, mp2650_of_match);

static const struct i2c_device_id mp2650_id[] = {
	{ "mp2650" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, mp2650_id);

static struct i2c_driver mp2650_driver = {
	.driver = {
		.name = "mp2650",
		.of_match_table = mp2650_of_match,
		.dev_groups = mp2650_groups,
	},
	.probe = mp2650_probe,
	.id_table = mp2650_id,
};
module_i2c_driver(mp2650_driver);

MODULE_DESCRIPTION("Monolithic Power Systems MP2650 charger driver");
MODULE_LICENSE("GPL");
