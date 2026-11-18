// SPDX-License-Identifier: GPL-2.0-only
/*
 * Novatek NT37707 DSC command-mode AMOLED panels made by CSOT, as fitted to
 * the Motorola razr ultra 2025 (leap): the 1224x2992 inner panel and the
 * 1080x1272 cover panel.
 *
 * The initialization sequences are the ones the phone's own device tree
 * gives for these panels (mot_csot_nt37707_697_1224x2992_dsc_cmd_v5 and
 * mot_csot_nt37707_1080x1272_dsc_cmd_cli_v5).
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/mod_devicetable.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/regulator/consumer.h>

#include <drm/display/drm_dsc.h>
#include <drm/display/drm_dsc_helper.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_modes.h>
#include <drm/drm_panel.h>
#include <drm/drm_probe_helper.h>

#include <video/mipi_display.h>

struct nt37707_desc {
	const struct drm_display_mode *mode;
	unsigned int width_mm;
	unsigned int height_mm;
	unsigned int slice_width;
	unsigned int slice_height;
	void (*on)(struct mipi_dsi_multi_context *dsi_ctx);
};

struct nt37707 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct drm_dsc_config dsc;
	struct gpio_desc *reset_gpio;
	struct gpio_desc *enable_gpio;
	struct regulator_bulk_data *supplies;
	const struct nt37707_desc *desc;
};

static const struct regulator_bulk_data nt37707_supplies[] = {
	{ .supply = "vddio" },
	{ .supply = "vci" },
	{ .supply = "vdd" },
};

#define NT37707_MAX_BRIGHTNESS		15584
#define NT37707_DEFAULT_BRIGHTNESS	8190

static inline struct nt37707 *to_nt37707(struct drm_panel *panel)
{
	return container_of(panel, struct nt37707, panel);
}

/* The vendor sequence: asserted 3 ms, released 1 ms, asserted 1 ms, released 20 ms */
static void nt37707_reset(struct nt37707 *ctx)
{
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(3000, 4000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	usleep_range(1000, 2000);
	gpiod_set_value_cansleep(ctx->reset_gpio, 0);
	msleep(20);
}

static void nt37707_inner_on(struct mipi_dsi_multi_context *dsi_ctx)
{
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0xa7);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe7, 0xc0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc5, 0x42, 0x22, 0x40);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0xdd, 0x06, 0x20, 0x10,
				     0xff, 0x00, 0x06, 0x20, 0x10, 0xff);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0x00, 0x06, 0x56, 0x1e,
				     0x08, 0xa9, 0x17, 0x06, 0x32, 0x16);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x14);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0x08, 0x88, 0x11, 0x06,
				     0x56, 0x0f, 0x09, 0x09, 0x0c, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x1e);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0x4d, 0x29, 0x08, 0xc4,
				     0x20, 0x06, 0x52, 0x1a, 0x08, 0xab);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x28);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc3, 0x14);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xdd, 0x00, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe9, 0x17, 0x04, 0x0f, 0x18);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x70);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0x03, 0x00, 0x80, 0x00,
				     0x12, 0x8a, 0x7b, 0x91, 0x80, 0x85, 0x88,
				     0x8c, 0x91, 0x96, 0x98, 0x9f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0xaf, 0x80, 0x80, 0x80,
				     0x80, 0x80, 0x80, 0x7c, 0x7f, 0x7f, 0x80,
				     0x80, 0x80, 0x80, 0x80, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x90);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0x80, 0x80, 0x70, 0x80,
				     0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
				     0x80, 0x80, 0x80, 0x80, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0xa0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0x80, 0x80, 0x80, 0x80,
				     0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80,
				     0x80, 0x80, 0x7f, 0x80, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0xb0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0x80, 0x80, 0x80, 0x7f,
				     0x7e, 0x7d, 0x7c, 0x80, 0x80, 0x80, 0x80,
				     0x80, 0x80, 0x81, 0x80, 0x7f);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0xd0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0x80, 0x80, 0x80, 0x82,
				     0x84, 0x85, 0x87, 0x8a, 0x8d, 0x8c, 0x92,
				     0x80, 0x80, 0x80, 0x83, 0x84);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0xe0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb9, 0x8a, 0x8d, 0x8f, 0x92,
				     0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x87,
				     0x89, 0x89, 0x80, 0x80, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfd, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x84);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf6, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x18);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf5, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x47);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf2, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x59);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x21);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x59);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x31);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x01, 0x89);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x15);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x01, 0x85);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6b, 0xff, 0xff);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x07);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6b, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6d, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5a, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x32);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf9, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x2a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe5, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf9, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfd, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfb, 0x40);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfe, 0x3c, 0x3c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x42);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x49);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf2, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfe, 0x3c, 0x3c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf6, 0x70, 0x70, 0x70, 0x70, 0x70);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x16);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x02, 0x74);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0d);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfb, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x17, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x2a, 0x00, 0x00, 0x04, 0xc7);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x2b, 0x00, 0x00, 0x0b, 0xaf);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5a, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x2f, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6d, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6d, 0x03);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8c, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0xd9);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xba, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5f, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x35, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x35, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x51, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x51, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x53, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x90, 0x03);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x90, 0x43);
	/* DSC: 8 bpc (0x89; stock 0xab is 10 bpc), see the probe */
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x91, 0x89, 0x28, 0x00, 0x10,
				     0xc2, 0x00, 0x02, 0x32, 0x01, 0x9c, 0x00,
				     0x08, 0x06, 0x67, 0x05, 0x9c, 0x10, 0xf0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc7, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x26, 0x00);
	mipi_dsi_dcs_exit_sleep_mode_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 120);
	mipi_dsi_dcs_set_display_on_multi(dsi_ctx);
}

static void nt37707_cover_on(struct mipi_dsi_multi_context *dsi_ctx)
{
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x47);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf2, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x59);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x21);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x59);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x82);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x09);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf2, 0xff);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc5, 0x0a, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xe5, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x32);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf9, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf9, 0x84);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfd, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfb, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x42);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x49);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf2, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x2a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x08);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfb, 0x40);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x23);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xd9, 0xcb, 0xc9, 0x13);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0b);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfd, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0a);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf6, 0x70, 0x70, 0x70, 0x70, 0x70);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x16);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf4, 0x02, 0x74);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x0d);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfb, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x81);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xfe, 0x3c, 0x3c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x06);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6d, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb2, 0x09);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xb2, 0x05, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x05);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc5, 0x00, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x31);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x01, 0x8c);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xff, 0xaa, 0x55, 0xa5, 0x80);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x15);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf8, 0x01, 0x89);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x17, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x2a, 0x00, 0x00, 0x04, 0x37);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x2b, 0x00, 0x00, 0x04, 0xf7);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x2f, 0x30);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6d, 0x04, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x8c, 0x10);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5f, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x35, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x51, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x04);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x51, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x53, 0x20);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x5a, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x90, 0x03);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x90, 0x43);
	/* DSC: 8 bpc (0x89; stock 0xab is 10 bpc), see the probe */
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x91, 0x89, 0x28, 0x00, 0x0c,
				     0xc2, 0x00, 0x02, 0x0e, 0x01, 0x1f, 0x00,
				     0x07, 0x08, 0xbb, 0x08, 0x7a, 0x10, 0xf0);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xf0, 0x55, 0xaa, 0x52, 0x08, 0x01);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x6f, 0x02);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0xc7, 0x00, 0x00);
	mipi_dsi_dcs_write_seq_multi(dsi_ctx, 0x26, 0x00);
	mipi_dsi_dcs_exit_sleep_mode_multi(dsi_ctx);
	mipi_dsi_msleep(dsi_ctx, 120);
	mipi_dsi_dcs_set_display_on_multi(dsi_ctx);
}

static int nt37707_off(struct nt37707 *ctx)
{
	struct mipi_dsi_device *dsi = ctx->dsi;
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = dsi };

	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;

	mipi_dsi_dcs_set_display_off_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 100);
	mipi_dsi_dcs_enter_sleep_mode_multi(&dsi_ctx);
	mipi_dsi_msleep(&dsi_ctx, 120);

	return dsi_ctx.accum_err;
}

static int nt37707_prepare(struct drm_panel *panel)
{
	struct nt37707 *ctx = to_nt37707(panel);
	struct mipi_dsi_device *dsi = ctx->dsi;
	struct mipi_dsi_multi_context dsi_ctx = { .dsi = dsi };
	struct drm_dsc_picture_parameter_set pps;
	int ret;

	ret = regulator_bulk_enable(ARRAY_SIZE(nt37707_supplies), ctx->supplies);
	if (ret < 0)
		return ret;

	gpiod_set_value_cansleep(ctx->enable_gpio, 1);
	usleep_range(1000, 2000);

	nt37707_reset(ctx);

	dsi->mode_flags |= MIPI_DSI_MODE_LPM;
	ctx->desc->on(&dsi_ctx);
	drm_dsc_pps_payload_pack(&pps, &ctx->dsc);
	mipi_dsi_picture_parameter_set_multi(&dsi_ctx, &pps);
	mipi_dsi_compression_mode_multi(&dsi_ctx, true);
	dsi->mode_flags &= ~MIPI_DSI_MODE_LPM;
	if (dsi_ctx.accum_err) {
		ret = dsi_ctx.accum_err;
		goto err;
	}

	return 0;

err:
	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	gpiod_set_value_cansleep(ctx->enable_gpio, 0);
	regulator_bulk_disable(ARRAY_SIZE(nt37707_supplies), ctx->supplies);

	return ret;
}

static int nt37707_unprepare(struct drm_panel *panel)
{
	struct nt37707 *ctx = to_nt37707(panel);
	int ret;

	ret = nt37707_off(ctx);
	if (ret < 0)
		dev_err(&ctx->dsi->dev, "Failed to un-initialize panel: %d\n", ret);

	gpiod_set_value_cansleep(ctx->reset_gpio, 1);
	gpiod_set_value_cansleep(ctx->enable_gpio, 0);
	regulator_bulk_disable(ARRAY_SIZE(nt37707_supplies), ctx->supplies);

	return 0;
}

static int nt37707_get_modes(struct drm_panel *panel,
			     struct drm_connector *connector)
{
	struct nt37707 *ctx = to_nt37707(panel);

	return drm_connector_helper_get_modes_fixed(connector, ctx->desc->mode);
}

static const struct drm_panel_funcs nt37707_panel_funcs = {
	.prepare = nt37707_prepare,
	.unprepare = nt37707_unprepare,
	.get_modes = nt37707_get_modes,
};

static int nt37707_bl_update_status(struct backlight_device *bl)
{
	struct mipi_dsi_device *dsi = bl_get_data(bl);
	u16 brightness = backlight_get_brightness(bl);

	return mipi_dsi_dcs_set_display_brightness_large(dsi, brightness);
}

static const struct backlight_ops nt37707_bl_ops = {
	.update_status = nt37707_bl_update_status,
};

static struct backlight_device *nt37707_create_backlight(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	const struct backlight_properties props = {
		.type = BACKLIGHT_RAW,
		.brightness = NT37707_DEFAULT_BRIGHTNESS,
		.max_brightness = NT37707_MAX_BRIGHTNESS,
	};

	return devm_backlight_device_register(dev, dev_name(dev), dev, dsi,
					      &nt37707_bl_ops, &props);
}

static int nt37707_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct nt37707 *ctx;
	int ret;

	ctx = devm_drm_panel_alloc(dev, struct nt37707, panel,
				   &nt37707_panel_funcs, DRM_MODE_CONNECTOR_DSI);
	if (IS_ERR(ctx))
		return PTR_ERR(ctx);

	ctx->desc = of_device_get_match_data(dev);
	if (!ctx->desc)
		return -ENODEV;

	ret = devm_regulator_bulk_get_const(dev, ARRAY_SIZE(nt37707_supplies),
					    nt37707_supplies, &ctx->supplies);
	if (ret < 0)
		return ret;

	ctx->reset_gpio = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->reset_gpio),
				     "Failed to get reset-gpios\n");

	ctx->enable_gpio = devm_gpiod_get_optional(dev, "enable", GPIOD_OUT_LOW);
	if (IS_ERR(ctx->enable_gpio))
		return dev_err_probe(dev, PTR_ERR(ctx->enable_gpio),
				     "Failed to get enable-gpios\n");

	ctx->dsi = dsi;
	mipi_dsi_set_drvdata(dsi, ctx);

	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_CLOCK_NON_CONTINUOUS;

	ctx->panel.prepare_prev_first = true;
	ctx->panel.backlight = nt37707_create_backlight(dsi);
	if (IS_ERR(ctx->panel.backlight))
		return dev_err_probe(dev, PTR_ERR(ctx->panel.backlight),
				     "Failed to create backlight\n");

	drm_panel_add(&ctx->panel);

	/* These panels only take DSC-compressed pixels */
	dsi->dsc = &ctx->dsc;
	ctx->dsc.dsc_version_major = 1;
	ctx->dsc.dsc_version_minor = 1;
	ctx->dsc.slice_width = ctx->desc->slice_width;
	ctx->dsc.slice_height = ctx->desc->slice_height;
	ctx->dsc.slice_count = ctx->desc->mode->hdisplay / ctx->desc->slice_width;
	/*
	 * Stock runs these panels at 10 bpc, but with 10 bpc the SM8750's DSC
	 * path gave a noise picture here; at 8 bpc (the panel's own DSC
	 * register set to match) both panels show a clean picture.
	 */
	ctx->dsc.bits_per_component = 8;
	ctx->dsc.bits_per_pixel = 8 << 4; /* 4 fractional bits */
	ctx->dsc.block_pred_enable = true;

	ret = mipi_dsi_attach(dsi);
	if (ret < 0) {
		drm_panel_remove(&ctx->panel);
		return dev_err_probe(dev, ret, "Failed to attach to DSI host\n");
	}

	return 0;
}

static void nt37707_remove(struct mipi_dsi_device *dsi)
{
	struct nt37707 *ctx = mipi_dsi_get_drvdata(dsi);
	int ret;

	ret = mipi_dsi_detach(dsi);
	if (ret < 0)
		dev_err(&dsi->dev, "Failed to detach from DSI host: %d\n", ret);

	drm_panel_remove(&ctx->panel);
}

/* Default stock timings: 120 Hz, porches from the vendor device tree */
static const struct drm_display_mode nt37707_inner_mode = {
	.clock = (1224 + 20 + 16 + 16) * (2992 + 2 + 2 + 2) * 120 / 1000,
	.hdisplay = 1224,
	.hsync_start = 1224 + 20,
	.hsync_end = 1224 + 20 + 16,
	.htotal = 1224 + 20 + 16 + 16,
	.vdisplay = 2992,
	.vsync_start = 2992 + 2,
	.vsync_end = 2992 + 2 + 2,
	.vtotal = 2992 + 2 + 2 + 2,
	.width_mm = 67,
	.height_mm = 164,
	.type = DRM_MODE_TYPE_DRIVER,
};

static const struct drm_display_mode nt37707_cover_mode = {
	.clock = (1080 + 58 + 16 + 36) * (1272 + 30 + 4 + 16) * 120 / 1000,
	.hdisplay = 1080,
	.hsync_start = 1080 + 58,
	.hsync_end = 1080 + 58 + 16,
	.htotal = 1080 + 58 + 16 + 36,
	.vdisplay = 1272,
	.vsync_start = 1272 + 30,
	.vsync_end = 1272 + 30 + 4,
	.vtotal = 1272 + 30 + 4 + 16,
	.type = DRM_MODE_TYPE_DRIVER,
};

static const struct nt37707_desc nt37707_inner_desc = {
	.mode = &nt37707_inner_mode,
	.slice_width = 612,
	.slice_height = 16,
	.on = nt37707_inner_on,
};

static const struct nt37707_desc nt37707_cover_desc = {
	.mode = &nt37707_cover_mode,
	.slice_width = 540,
	.slice_height = 12,
	.on = nt37707_cover_on,
};

static const struct of_device_id nt37707_of_match[] = {
	{ .compatible = "motorola,leap-nt37707-inner", .data = &nt37707_inner_desc },
	{ .compatible = "motorola,leap-nt37707-cover", .data = &nt37707_cover_desc },
	{ }
};
MODULE_DEVICE_TABLE(of, nt37707_of_match);

static struct mipi_dsi_driver nt37707_driver = {
	.probe = nt37707_probe,
	.remove = nt37707_remove,
	.driver = {
		.name = "panel-novatek-nt37707",
		.of_match_table = nt37707_of_match,
	},
};
module_mipi_dsi_driver(nt37707_driver);

MODULE_DESCRIPTION("Novatek NT37707 (CSOT) DSC panels of the Motorola razr ultra 2025");
MODULE_LICENSE("GPL");
