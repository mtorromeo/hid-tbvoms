// SPDX-License-Identifier: GPL-2.0-or-later
/*
 * HID driver for Turtle Beach VelocityOne Multi-Shift
 *
 * Copyright (c) 2025 Massimiliano Torromeo <massimiliano.torromeo@gmail.com>
 */

#include <linux/hid.h>
#include <linux/input.h>
#include <linux/module.h>
#include <linux/unaligned.h>

#define TURTLEBEACH_VENDOR_ID			0x10f5
#define VELOCITYONE_MULTISHIFT_PRODUCT_ID	0x7096

#define REPORT_ID_INPUT	0x01
#define REPORT_ID_MODE	0x24

struct tbvoms_drvdata {
	struct input_dev *input;
};

static int tbvoms_input_open(struct input_dev *dev)
{
	struct hid_device *hdev = input_get_drvdata(dev);

	hid_dbg(hdev, "Input device opened\n");
	return hid_hw_open(hdev);
}

static void tbvoms_input_close(struct input_dev *dev)
{
	struct hid_device *hdev = input_get_drvdata(dev);

	hid_dbg(hdev, "Input device closed\n");
	hid_hw_close(hdev);
}

static int tbvoms_raw_event(struct hid_device *hdev, struct hid_report *report, u8 *data, int size)
{
	struct tbvoms_drvdata *drvdata = hid_get_drvdata(hdev);
	struct input_dev *input;

	if (!drvdata) {
		hid_err(hdev, "raw_event: drvdata is NULL\n");
		return 0;
	}

	input = drvdata->input;
	if (!input) {
		hid_err(hdev, "raw_event: input is NULL\n");
		return 0;
	}

	/* Debug: log all received reports */
	hid_dbg(hdev, "raw_event: report_id=%d size=%d\n", data[0], size);

	/* Report ID is the first byte (data[0]) */
	if (data[0] == REPORT_ID_INPUT && size >= 5) {
		/* Byte 1: Gears (8 bits) */
		u8 gear_state = data[1];

		input_report_key(input, BTN_0, gear_state & BIT(0));
		input_report_key(input, BTN_1, gear_state & BIT(1));
		input_report_key(input, BTN_2, gear_state & BIT(2));
		input_report_key(input, BTN_3, gear_state & BIT(3));
		input_report_key(input, BTN_4, gear_state & BIT(4));
		input_report_key(input, BTN_5, gear_state & BIT(5));
		input_report_key(input, BTN_6, gear_state & BIT(6));
		input_report_key(input, BTN_7, gear_state & BIT(7));

		/* Byte 2: Buttons */
		u8 button_state = data[2];

		input_report_key(input, BTN_GEAR_UP, button_state & BIT(0));
		input_report_key(input, BTN_GEAR_DOWN, button_state & BIT(1));
		input_report_key(input, BTN_MODE, button_state & BIT(2));

		/* Byte 3-4: Handbrake (Little Endian) */
		u16 handbrake = get_unaligned_le16(&data[3]);

		input_report_abs(input, ABS_Y, handbrake);

		input_sync(input);
		/* Stop processing (don't let generic hid driver handle this) */
		return 1;
	}

	if (data[0] == REPORT_ID_MODE && size == 64) {
		u8 mode_byte_1 = data[18];
		u8 mode_byte_2 = data[63];

		if (mode_byte_1 == 4 && mode_byte_2 == 0)
			hid_dbg(hdev, "Mode: H-Pattern\n");
		else if (mode_byte_1 == 0 && mode_byte_2 == 1)
			hid_dbg(hdev, "Mode: Sequential\n");
		else if (mode_byte_1 == 8 && mode_byte_2 == 2)
			hid_dbg(hdev, "Mode: Handbrake\n");

		return 1;
	}

	return 0;
}

static int tbvoms_input_mapping(struct hid_device *hdev, struct hid_input *hi,
				 struct hid_field *field, struct hid_usage *usage,
				 unsigned long **bit, int *max)
{
	/*
	 * Return -1 to ignore all default mappings
	 * We'll handle everything in raw_event
	 */
	return -1;
}

static int tbvoms_probe(struct hid_device *hdev, const struct hid_device_id *id)
{
	int ret;
	struct tbvoms_drvdata *drvdata;

	hid_dbg(hdev, "Probe called\n");

	/* Allocate driver data */
	drvdata = devm_kzalloc(&hdev->dev, sizeof(*drvdata), GFP_KERNEL);
	if (!drvdata)
		return -ENOMEM;

	hid_set_drvdata(hdev, drvdata);

	/* Parse HID report descriptor */
	ret = hid_parse(hdev);
	if (ret) {
		hid_err(hdev, "parse failed\n");
		return ret;
	}

	/* Start hardware with HIDINPUT to enable report flow */
	ret = hid_hw_start(hdev, HID_CONNECT_HIDINPUT | HID_CONNECT_HIDRAW);
	if (ret) {
		hid_err(hdev, "hw start failed\n");
		return ret;
	}

	hid_dbg(hdev, "Driver probe completed\n");
	return 0;
}

static int tbvoms_input_configured(struct hid_device *hdev, struct hid_input *hi)
{
	struct tbvoms_drvdata *drvdata = hid_get_drvdata(hdev);
	struct input_dev *input;
	int ret;

	hid_dbg(hdev, "Input configured called\n");

	/* Allocate our custom input device */
	input = devm_input_allocate_device(&hdev->dev);
	if (!input)
		return -ENOMEM;

	drvdata->input = input;
	input->name = "Turtle Beach VelocityOne Multi-Shift";
	input->phys = hdev->phys;
	input->uniq = hdev->uniq;
	input->id.bustype = BUS_USB;
	input->id.vendor  = TURTLEBEACH_VENDOR_ID;
	input->id.product = VELOCITYONE_MULTISHIFT_PRODUCT_ID;
	input->id.version = 0x0001;

	input->open = tbvoms_input_open;
	input->close = tbvoms_input_close;
	input_set_drvdata(input, hdev);

	/* Set capabilities */
	__set_bit(EV_KEY, input->evbit);
	__set_bit(BTN_0, input->keybit);
	__set_bit(BTN_1, input->keybit);
	__set_bit(BTN_2, input->keybit);
	__set_bit(BTN_3, input->keybit);
	__set_bit(BTN_4, input->keybit);
	__set_bit(BTN_5, input->keybit);
	__set_bit(BTN_6, input->keybit);
	__set_bit(BTN_7, input->keybit);
	__set_bit(BTN_GEAR_UP, input->keybit);
	__set_bit(BTN_GEAR_DOWN, input->keybit);
	__set_bit(BTN_MODE, input->keybit);

	__set_bit(EV_ABS, input->evbit);
	/* Add X axis for joystick detection (unused) */
	input_set_abs_params(input, ABS_X, 0, 255, 0, 0);
	/* Handbrake on Y axis */
	input_set_abs_params(input, ABS_Y, 0, 65535, 0, 0);

	/* Register our custom input device */
	ret = input_register_device(input);
	if (ret) {
		hid_err(hdev, "failed to register custom input device\n");
		return ret;
	}

	hid_dbg(hdev, "Custom input device registered\n");
	return 0;
}

static void tbvoms_remove(struct hid_device *hdev)
{
	hid_hw_stop(hdev);
}

static const struct hid_device_id tbvoms_devices[] = {
	{ HID_USB_DEVICE(TURTLEBEACH_VENDOR_ID, VELOCITYONE_MULTISHIFT_PRODUCT_ID) },
	{}
};
MODULE_DEVICE_TABLE(hid, tbvoms_devices);

static struct hid_driver tbvoms_driver = {
	.name = "hid-tbvoms",
	.id_table = tbvoms_devices,
	.probe = tbvoms_probe,
	.remove = tbvoms_remove,
	.raw_event = tbvoms_raw_event,
	.input_mapping = tbvoms_input_mapping,
	.input_configured = tbvoms_input_configured,
};
module_hid_driver(tbvoms_driver);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Massimiliano Torromeo <massimiliano.torromeo@gmail.com>");
MODULE_DESCRIPTION("HID Driver for Turtle Beach VelocityOne Multi-Shift");
