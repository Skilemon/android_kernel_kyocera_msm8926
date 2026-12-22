// SPDX-License-Identifier: GPL-2.0
/*
 * Novatek NT35590 540x960 video mode MIPI DSI panel.
 *
 * This is the panel the Kyocera KC-01 (msm8926) boots with: the stock
 * device tree node qcom,mdss_dsi_nt35590_720p_video is the preferred
 * primary panel in the board-id 8 device tree.  The initialisation
 * sequence and timings below are copied from that node
 * (qcom,mdss-dsi-on-command_lab and the porch values).
 */

#include <linux/backlight.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/of_device.h>

#include <drm/drmP.h>
#include <drm/drm_mipi_dsi.h>
#include <drm/drm_panel.h>

#include <video/mipi_display.h>

struct nt35590_cmd {
	const u8 *data;
	u8 len;
	u16 delay_ms;
};

static const struct nt35590_cmd nt35590_init_seq[] = {
	{ .data = (const u8[]){ 0xb9,0xff,0x83,0x89 }, .len = 4, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xba,0x41,0x93 }, .len = 3, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xc6,0x08 }, .len = 2, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xde,0x05 }, .len = 2, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xb1,0x00,0x00,0x04,0xe3,0x9a,0x10,0x11,0xbf,0xef,0x1b,0x23,0x23,0x23,0x42,0x00,0x58,0xf5,0x20,0x00 }, .len = 20, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xb4,0x80,0x08,0x00,0x32,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x37,0x0a,0x40,0x04,0x37,0x0a,0x40,0x14,0x50,0x55,0x0a }, .len = 24, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xb2,0x00,0x00,0x78,0x08,0x03,0x3f,0x80 }, .len = 8, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xc1,0x01,0x02,0x08,0x17,0x20,0x27,0x2d,0x32,0x38,0x40,0x48,0x4f,0x57,0x5f,0x67,0x70,0x79,0x81,0x89,0x91,0x99,0xa1,0xa8,0xb0,0xb9,0xc2,0xc9,0xd0,0xd9,0xe2,0xe9,0xf3,0xfa,0xff,0xd0,0xaf,0xdf,0xa9,0xa9,0x3d,0x79,0x92,0xc0,0x02,0x08,0x17,0x20,0x27,0x2d,0x32,0x38,0x40,0x48,0x4f,0x57,0x5f,0x67,0x70,0x79,0x81,0x89,0x91,0x99,0xa1,0xa8,0xb0,0xb9,0xc2,0xc9,0xd0,0xd9,0xe2,0xe9,0xf3,0xfa,0xff,0xd0,0xaf,0xdf,0xa9,0xa9,0x3d,0x79,0x92,0xc0,0x02,0x08,0x17,0x20,0x27,0x2d,0x32,0x38,0x40,0x48,0x4f,0x57,0x5f,0x67,0x70,0x79,0x81,0x89,0x91,0x99,0xa1,0xa8,0xb0,0xb9,0xc2,0xc9,0xd0,0xd9,0xe2,0xe9,0xf3,0xfa,0xff,0xd0,0xaf,0xdf,0xa9,0xa9,0x3d,0x79,0x92,0xc0 }, .len = 128, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xd5,0x00,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x60,0x00,0x99,0x88,0x99,0x88,0x88,0x32,0x88,0x10,0x88,0x76,0x88,0x54,0x10,0x32,0x88,0x88,0x88,0x88,0x88,0x88,0x99,0x88,0x99,0x88,0x45,0x88,0x67,0x88,0x01,0x88,0x23,0x23,0x01,0x88,0x88,0x88,0x88,0x88 }, .len = 49, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xe0,0x00,0x05,0x06,0x16,0x19,0x24,0x0c,0x26,0x06,0x09,0x0c,0x10,0x13,0x0f,0x13,0x10,0x16,0x10,0x1e,0x1f,0x2f,0x32,0x3e,0x25,0x3f,0x06,0x09,0x0c,0x10,0x13,0x0f,0x13,0x10,0x16 }, .len = 35, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xb6,0x00,0xa5,0x00,0xa5 }, .len = 5, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xcc,0x0e }, .len = 2, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xe6,0x00 }, .len = 2, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xe3,0x00 }, .len = 2, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xe5,0x00,0x00,0x08,0x06,0x04,0x00,0x80,0x20,0x20,0x10,0x00,0x00,0x00,0x00,0x00,0x00,0x80,0x0a }, .len = 19, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xe2,0x40,0x00,0x00,0x05,0x05,0x1d,0x1d,0x1d,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 }, .len = 18, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xcb,0x07,0x07 }, .len = 3, .delay_ms = 0 },
	{ .data = (const u8[]){ 0xbb,0x00,0x00,0xff,0x00 }, .len = 5, .delay_ms = 0 },
	{ .data = (const u8[]){ 0x11 }, .len = 1, .delay_ms = 120 },
	{ .data = (const u8[]){ 0x29 }, .len = 1, .delay_ms = 10 },
	{ .data = (const u8[]){ 0x51,0xff }, .len = 2, .delay_ms = 5 },
	{ .data = (const u8[]){ 0xc6,0xec }, .len = 2, .delay_ms = 5 },
	{ .data = (const u8[]){ 0xc9,0x0f,0x02,0x1e,0x1d,0x00,0x80 }, .len = 7, .delay_ms = 5 },
	{ .data = (const u8[]){ 0x55,0x02 }, .len = 2, .delay_ms = 5 },
	{ .data = (const u8[]){ 0xca,0x2e,0x2d,0x2c,0x2a,0x28,0x26,0x24,0x22,0x20 }, .len = 10, .delay_ms = 5 },
	{ .data = (const u8[]){ 0x53,0x24 }, .len = 2, .delay_ms = 5 },
	{ .data = (const u8[]){ 0x5e,0x00 }, .len = 2, .delay_ms = 10 },
};

static const struct nt35590_cmd nt35590_off_seq[] = {
	{ .data = (const u8[]){ MIPI_DCS_SET_DISPLAY_OFF }, .len = 1, .delay_ms = 50 },
	{ .data = (const u8[]){ MIPI_DCS_ENTER_SLEEP_MODE }, .len = 1, .delay_ms = 120 },
};

static const struct drm_display_mode nt35590_mode = {
	.clock = 36968,
	.hdisplay = 540,
	.hsync_start = 563,
	.hsync_end = 595,
	.htotal = 630,
	.vdisplay = 960,
	.vsync_start = 966,
	.vsync_end = 968,
	.vtotal = 978,
	.vrefresh = 60,
};

struct nt35590 {
	struct drm_panel panel;
	struct mipi_dsi_device *dsi;
	struct gpio_desc *reset;
	struct backlight_device *backlight;
};

static inline struct nt35590 *panel_to_nt35590(struct drm_panel *panel)
{
	return container_of(panel, struct nt35590, panel);
}

static int nt35590_send_seq(struct nt35590 *ctx,
			    const struct nt35590_cmd *seq, int count)
{
	struct mipi_dsi_device *dsi = ctx->dsi;
	int i, ret;

	for (i = 0; i < count; i++) {
		ret = mipi_dsi_dcs_write_buffer(dsi, seq[i].data, seq[i].len);
		if (ret < 0) {
			dev_err(&dsi->dev, "command %d failed: %d\n", i, ret);
			return ret;
		}
		if (seq[i].delay_ms)
			msleep(seq[i].delay_ms);
	}

	return 0;
}

static int nt35590_prepare(struct drm_panel *panel)
{
	struct nt35590 *ctx = panel_to_nt35590(panel);

	if (ctx->reset) {
		/* qcom,mdss-dsi-reset-sequence = <1 20 0 1 1 20> */
		gpiod_set_value_cansleep(ctx->reset, 1);
		msleep(20);
		gpiod_set_value_cansleep(ctx->reset, 0);
		msleep(1);
		gpiod_set_value_cansleep(ctx->reset, 1);
		msleep(20);
	}

	return nt35590_send_seq(ctx, nt35590_init_seq,
				ARRAY_SIZE(nt35590_init_seq));
}

static int nt35590_enable(struct drm_panel *panel)
{
	struct nt35590 *ctx = panel_to_nt35590(panel);

	return backlight_enable(ctx->backlight);
}

static int nt35590_disable(struct drm_panel *panel)
{
	struct nt35590 *ctx = panel_to_nt35590(panel);

	return backlight_disable(ctx->backlight);
}

static int nt35590_unprepare(struct drm_panel *panel)
{
	struct nt35590 *ctx = panel_to_nt35590(panel);

	return nt35590_send_seq(ctx, nt35590_off_seq,
				ARRAY_SIZE(nt35590_off_seq));
}

static int nt35590_get_modes(struct drm_panel *panel)
{
	struct drm_display_mode *mode;

	mode = drm_mode_duplicate(panel->drm, &nt35590_mode);
	if (!mode)
		return -ENOMEM;

	drm_mode_set_name(mode);
	drm_mode_probed_add(panel->connector, mode);

	panel->connector->display_info.width_mm = 56;
	panel->connector->display_info.height_mm = 99;
	panel->connector->display_info.bpc = 8;

	return 1;
}

static const struct drm_panel_funcs nt35590_funcs = {
	.disable = nt35590_disable,
	.unprepare = nt35590_unprepare,
	.prepare = nt35590_prepare,
	.enable = nt35590_enable,
	.get_modes = nt35590_get_modes,
};

static int nt35590_probe(struct mipi_dsi_device *dsi)
{
	struct device *dev = &dsi->dev;
	struct nt35590 *ctx;
	int ret;

	ctx = devm_kzalloc(dev, sizeof(*ctx), GFP_KERNEL);
	if (!ctx)
		return -ENOMEM;

	ctx->reset = devm_gpiod_get_optional(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(ctx->reset)) {
		dev_err(dev, "failed to get reset gpio: %ld\n",
			PTR_ERR(ctx->reset));
		return PTR_ERR(ctx->reset);
	}

	ctx->backlight = devm_of_find_backlight(dev);
	if (IS_ERR(ctx->backlight))
		return PTR_ERR(ctx->backlight);
	if (ctx->backlight)
		backlight_disable(ctx->backlight);

	ctx->dsi = dsi;
	dsi->lanes = 4;
	dsi->format = MIPI_DSI_FMT_RGB888;
	dsi->mode_flags = MIPI_DSI_MODE_VIDEO |
			  MIPI_DSI_MODE_VIDEO_SYNC_PULSE;

	drm_panel_init(&ctx->panel);
	ctx->panel.funcs = &nt35590_funcs;
	ctx->panel.dev = dev;
	mipi_dsi_set_drvdata(dsi, ctx);

	ret = drm_panel_add(&ctx->panel);
	if (ret < 0)
		return ret;

	ret = mipi_dsi_attach(dsi);
	if (ret < 0)
		drm_panel_remove(&ctx->panel);

	return ret;
}

static int nt35590_remove(struct mipi_dsi_device *dsi)
{
	struct nt35590 *ctx = mipi_dsi_get_drvdata(dsi);

	mipi_dsi_detach(dsi);
	drm_panel_remove(&ctx->panel);

	return 0;
}

static void nt35590_shutdown(struct mipi_dsi_device *dsi)
{
	struct nt35590 *ctx = mipi_dsi_get_drvdata(dsi);

	nt35590_unprepare(&ctx->panel);
}

static const struct of_device_id nt35590_of_match[] = {
	{ .compatible = "novatek,nt35590" },
	{ }
};
MODULE_DEVICE_TABLE(of, nt35590_of_match);

static struct mipi_dsi_driver nt35590_driver = {
	.driver = {
		.name = "panel-novatek-nt35590",
		.of_match_table = nt35590_of_match,
	},
	.probe = nt35590_probe,
	.remove = nt35590_remove,
	.shutdown = nt35590_shutdown,
};
module_mipi_dsi_driver(nt35590_driver);

MODULE_AUTHOR("Skilemon");
MODULE_DESCRIPTION("Novatek NT35590 540x960 DSI panel");
MODULE_LICENSE("GPL v2");
