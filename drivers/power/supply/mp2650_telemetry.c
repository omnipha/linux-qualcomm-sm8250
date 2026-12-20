// SPDX-License-Identifier: GPL-2.0-only
/*
 * Strictly read-only telemetry driver for MPS MP2650 2-4 cell charger.
 *
 * Exposes live input/battery/system status and 10-bit ADC telemetry via
 * power_supply and sysfs without issuing any I2C register writes.
 *
 * REG14h (Fault Register) is intentionally NOT read because MPS charger
 * fault registers are latched/clear-on-read; polling it would destroy
 * historical fault flags before a full charger driver or diagnostic reads
 * them.
 */

#include <linux/bits.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/power_supply.h>
#include <linux/sysfs.h>

#define MP2650_REG_STATUS		0x13
#define MP2650_STATUS_VIN_PG		BIT(1)
#define MP2650_STATUS_CHG_MASK		GENMASK(3, 2)
#define MP2650_STATUS_CHG_SHIFT		2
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

struct mp2650_tel {
	struct i2c_client *client;
	struct power_supply *psy;
};

static int mp2650_tel_read_byte(struct mp2650_tel *mp, u8 reg, u8 *val)
{
	int ret = i2c_smbus_read_byte_data(mp->client, reg);

	if (ret < 0)
		return ret;
	*val = ret;
	return 0;
}

static int mp2650_tel_read_adc(struct mp2650_tel *mp, u8 reg, u32 step_u,
			       int *val)
{
	int raw = i2c_smbus_read_word_data(mp->client, reg);

	if (raw < 0)
		return raw;
	/* 10-bit reading occupies bits [15:6] of the little-endian word. */
	*val = ((u16)raw >> 6) * step_u;
	return 0;
}

static int mp2650_tel_get_status(struct mp2650_tel *mp, int *val)
{
	u8 st;
	int ret;

	ret = mp2650_tel_read_byte(mp, MP2650_REG_STATUS, &st);
	if (ret)
		return ret;

	switch ((st & MP2650_STATUS_CHG_MASK) >> MP2650_STATUS_CHG_SHIFT) {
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

static enum power_supply_property mp2650_tel_props[] = {
	POWER_SUPPLY_PROP_MANUFACTURER,
	POWER_SUPPLY_PROP_MODEL_NAME,
	POWER_SUPPLY_PROP_ONLINE,
	POWER_SUPPLY_PROP_STATUS,
	POWER_SUPPLY_PROP_VOLTAGE_NOW,
	POWER_SUPPLY_PROP_CURRENT_NOW,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE,
	POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT,
	POWER_SUPPLY_PROP_POWER_NOW,
};

static int mp2650_tel_get_property(struct power_supply *psy,
				   enum power_supply_property psp,
				   union power_supply_propval *val)
{
	struct mp2650_tel *mp = power_supply_get_drvdata(psy);
	u8 regval;
	int ret;

	switch (psp) {
	case POWER_SUPPLY_PROP_MANUFACTURER:
		val->strval = "Monolithic Power Systems";
		return 0;
	case POWER_SUPPLY_PROP_MODEL_NAME:
		val->strval = "MP2650";
		return 0;
	case POWER_SUPPLY_PROP_ONLINE:
		ret = mp2650_tel_read_byte(mp, MP2650_REG_STATUS, &regval);
		if (!ret)
			val->intval = !!(regval & MP2650_STATUS_VIN_PG);
		return ret;
	case POWER_SUPPLY_PROP_STATUS:
		return mp2650_tel_get_status(mp, &val->intval);
	case POWER_SUPPLY_PROP_VOLTAGE_NOW:
		return mp2650_tel_read_adc(mp, MP2650_REG_VIN_ADC, 25000,
					   &val->intval);
	case POWER_SUPPLY_PROP_CURRENT_NOW:
		return mp2650_tel_read_adc(mp, MP2650_REG_IIN_ADC, 6250,
					   &val->intval);
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_VOLTAGE:
		return mp2650_tel_read_adc(mp, MP2650_REG_VBAT_ADC, 12500,
					   &val->intval);
	case POWER_SUPPLY_PROP_CONSTANT_CHARGE_CURRENT:
		return mp2650_tel_read_adc(mp, MP2650_REG_ICHG_ADC, 12500,
					   &val->intval);
	case POWER_SUPPLY_PROP_POWER_NOW:
		return mp2650_tel_read_adc(mp, MP2650_REG_PSYS_ADC, 125000,
					   &val->intval);
	default:
		return -EINVAL;
	}
}

#define MP2650_ADC_ATTR(name, reg, step)				\
static ssize_t name##_show(struct device *dev,				\
			   struct device_attribute *attr, char *buf)	\
{									\
	struct mp2650_tel *mp = dev_get_drvdata(dev);			\
	int val, ret;							\
									\
	ret = mp2650_tel_read_adc(mp, reg, step, &val);			\
	if (ret)							\
		return ret;						\
	return sysfs_emit(buf, "%d\n", val);				\
}									\
static DEVICE_ATTR_RO(name)

#define MP2650_HEX_ATTR(name, reg)					\
static ssize_t name##_show(struct device *dev,				\
			   struct device_attribute *attr, char *buf)	\
{									\
	struct mp2650_tel *mp = dev_get_drvdata(dev);			\
	u8 val;								\
	int ret;							\
									\
	ret = mp2650_tel_read_byte(mp, reg, &val);			\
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

static struct attribute *mp2650_tel_attrs[] = {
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
ATTRIBUTE_GROUPS(mp2650_tel);

static const struct power_supply_desc mp2650_tel_desc = {
	.name = "mp2650-charger",
	.type = POWER_SUPPLY_TYPE_USB,
	.properties = mp2650_tel_props,
	.num_properties = ARRAY_SIZE(mp2650_tel_props),
	.get_property = mp2650_tel_get_property,
};

static int mp2650_tel_probe(struct i2c_client *client)
{
	struct power_supply_config cfg = {};
	struct mp2650_tel *mp;
	u8 st, rev;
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

	ret = mp2650_tel_read_byte(mp, MP2650_REG_STATUS, &st);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read status register\n");

	ret = mp2650_tel_read_byte(mp, MP2650_REG_REV, &rev);
	if (ret)
		return dev_err_probe(&client->dev, ret,
				     "failed to read revision register\n");

	cfg.drv_data = mp;
	cfg.fwnode = dev_fwnode(&client->dev);

	mp->psy = devm_power_supply_register(&client->dev, &mp2650_tel_desc,
					     &cfg);
	if (IS_ERR(mp->psy))
		return dev_err_probe(&client->dev, PTR_ERR(mp->psy),
				     "failed to register power_supply\n");

	dev_info(&client->dev,
		 "read-only telemetry ready (status=0x%02x rev=0x%02x; REG14h fault skipped)\n",
		 st, rev);
	return 0;
}

static const struct of_device_id mp2650_tel_of_match[] = {
	{ .compatible = "mps,mp2650" },
	{ }
};
MODULE_DEVICE_TABLE(of, mp2650_tel_of_match);

static const struct i2c_device_id mp2650_tel_id[] = {
	{ "mp2650" },
	{ }
};
MODULE_DEVICE_TABLE(i2c, mp2650_tel_id);

static struct i2c_driver mp2650_tel_driver = {
	.driver = {
		.name = "mp2650-telemetry",
		.of_match_table = mp2650_tel_of_match,
		.dev_groups = mp2650_tel_groups,
	},
	.probe = mp2650_tel_probe,
	.id_table = mp2650_tel_id,
};
module_i2c_driver(mp2650_tel_driver);

MODULE_DESCRIPTION("MPS MP2650 read-only charger telemetry driver");
MODULE_LICENSE("GPL");
