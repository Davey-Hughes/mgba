/* Copyright (c) 2013-2016 Jeffrey Pfau
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at http://mozilla.org/MPL/2.0/. */
#include "util/test/suite.h"

#include <mgba/core/core.h>
#include <mgba/gba/core.h>
#include <mgba/internal/arm/macros.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/io.h>
#include <mgba/internal/gba/serialize.h>

M_TEST_DEFINE(create) {
	struct mCore* core = GBACoreCreate();
	assert_non_null(core);
	assert_true(core->init(core));
	core->deinit(core);
}

M_TEST_DEFINE(platform) {
	struct mCore* core = GBACoreCreate();
	assert_non_null(core);
	assert_true(core->platform(core) == mPLATFORM_GBA);
	assert_true(core->init(core));
	core->deinit(core);
}

M_TEST_DEFINE(reset) {
	struct mCore* core = GBACoreCreate();
	assert_non_null(core);
	assert_true(core->init(core));
	mCoreInitConfig(core, NULL);
	core->reset(core);
	mCoreConfigDeinit(&core->config);
	core->deinit(core);
}

M_TEST_DEFINE(loadNullROM) {
	struct mCore* core = GBACoreCreate();
	assert_non_null(core);
	assert_true(core->init(core));
	assert_false(core->loadROM(core, NULL));
	mCoreInitConfig(core, NULL);
	core->reset(core);
	mCoreConfigDeinit(&core->config);
	core->deinit(core);
}

static struct mCore* _resetCore(void) {
	struct mCore* core = GBACoreCreate();
	assert_non_null(core);
	assert_true(core->init(core));
	mCoreInitConfig(core, NULL);
	core->reset(core);
	return core;
}

static void _deinitCore(struct mCore* core) {
	mCoreConfigDeinit(&core->config);
	core->deinit(core);
}

// A state saved while line 10 is drawn with BG0 on in mode 0, loaded into a core with its own BG0CNT
static unsigned _loadedStallMask(uint16_t stateBg0cnt, uint16_t ownBg0cnt) {
	struct mCore* saver = _resetCore();
	struct GBASerializedState* state = malloc(sizeof(*state));
	assert_non_null(state);
	GBASerialize(saver->board, state);
	STORE_16(GBARegisterDISPCNTFillBg0Enable(0), GBA_REG_DISPCNT, state->io);
	STORE_16(stateBg0cnt, GBA_REG_BG0CNT, state->io);
	STORE_16(10, GBA_REG_VCOUNT, state->io);
	STORE_32(GBASerializedVideoFlagsSetMode(0, 2), 0, &state->video.flags);

	struct mCore* loader = _resetCore();
	struct GBA* gba = loader->board;
	gba->memory.io[GBA_REG(BG0CNT)] = ownBg0cnt;
	assert_true(GBADeserialize(gba, state));
	unsigned stallMask = gba->video.stallMask;

	free(state);
	_deinitCore(loader);
	_deinitCore(saver);
	return stallMask;
}

M_TEST_DEFINE(loadedStallMask) {
	assert_int_equal(_loadedStallMask(GBARegisterBGCNTFill256Color(0), 0), GBA_VSTALL_T8(0));
}

M_TEST_DEFINE(loadedStallMaskOwn) {
	assert_int_equal(_loadedStallMask(0, GBARegisterBGCNTFill256Color(0)), GBA_VSTALL_T4(0));
}

M_TEST_SUITE_DEFINE(GBACore,
	cmocka_unit_test(create),
	cmocka_unit_test(platform),
	cmocka_unit_test(reset),
	cmocka_unit_test(loadNullROM),
	cmocka_unit_test(loadedStallMask),
	cmocka_unit_test(loadedStallMaskOwn))
