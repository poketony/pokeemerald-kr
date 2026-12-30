#include "global.h"
#include "gpu_regs.h"
#include "multiboot.h"
#include "malloc.h"
#include "bg.h"
#include "graphics.h"
#include "main.h"
#include "sprite.h"
#include "task.h"
#include "scanline_effect.h"
#include "window.h"
#include "text.h"
#include "menu.h"
#include "m4a.h"

#define BERRY_FIX_TEXT_FONT 10

// Static type declarations

typedef struct {
    u8 state;
    u8 unk1;
    u16 unk2;
    struct MultiBootParam mb;
} berryfix_t;

// Static RAM declarations

static berryfix_t *berry_fix_mb_manager;

// Static ROM declarations

static void berry_fix_main(void);
static void berry_fix_gpu_set(void);
static int berry_fix_text_update(int);
static void berry_fix_text_print(int);
static void berry_fix_bg_hide(void);

// .rodata

static const u8 sText_BerryProgramUpdate[] = _("나무열매 문제 수리 프로그램");
static const u8 sText_RubySapphire[] = _("루비·사파이어");
static const u8 sText_Emerald[] = _("에메랄드");

static const u8 sText_BerryProgramWillBeUpdatedPressA[] = _("{SHIFT_DOWN 1}{SHIFT_TEXT 8}포켓몬스터 루비·사파이어의\n{SHIFT_DOWN 17}{SHIFT_TEXT 8}나무열매 문제 수리를 시작합니다\n{SHIFT_DOWN 41}{SHIFT_TEXT 8}{COLOR RED}{SHADOW LIGHT_RED}A 버튼을 눌러 주십시오");
static const u8 sText_EnsureGBAConnectionMatches[] = _("{SHIFT_DOWN 1}{SHIFT_TEXT 2}게임보이 어드밴스가 그림처럼\n{SHIFT_DOWN 17}{SHIFT_TEXT 2}연결되어 있는지 확인해 주십시오\n{SHIFT_DOWN 33}{SHIFT_TEXT 10}{COLOR RED}{SHADOW LIGHT_RED}맞다{SHIFT_TEXT 54}▶ A 버튼\n{SHIFT_DOWN 49}{SHIFT_TEXT 11}아니다{SHIFT_TEXT 54}▶ 전원을 끄고 다시 시도");
static const u8 sText_TurnOffPowerHoldingStartSelect[] = _("{SHIFT_DOWN 1}{SHIFT_TEXT 0}START 버튼과 SELECT 버튼을 누르면서\n{SHIFT_DOWN 17}{SHIFT_TEXT 0}루비·사파이어의 전원을 켜 주십시오\n{SHIFT_DOWN 33}{SHIFT_TEXT 0}그 후 위와 같은 화면이 나타나는지\n{SHIFT_DOWN 49}{SHIFT_TEXT 1}확인해 주십시오");
static const u8 sText_TransmittingPleaseWait[] = _("{SHIFT_DOWN 1}{SHIFT_TEXT 2}통신 중입니다\n{SHIFT_DOWN 17}{SHIFT_TEXT 3}잠시 기다려 주십시오\n{SHIFT_DOWN 49}{SHIFT_TEXT 10}{COLOR RED}{SHADOW LIGHT_RED}케이블을 뽑거나 꽂지 마십시오");
static const u8 sText_PleaseFollowInstructionsOnScreen[] = _("{SHIFT_DOWN 1}{SHIFT_TEXT 0}루비·사파이어의 화면에\n{SHIFT_DOWN 18}{SHIFT_TEXT 2}따라 주십시오");
static const u8 sText_TransmissionFailureTryAgain[] = _("{SHIFT_DOWN 9}{SHIFT_TEXT 10}통신에 실패했습니다\n{SHIFT_DOWN 41}{SHIFT_TEXT 11}{COLOR RED}{SHADOW LIGHT_RED}다시 한번 시도해 주십시오");

static const struct BgTemplate sBerryFixBgTemplates[] = {
    {
        .bg = 0, 
        .charBaseIndex = 0, 
        .mapBaseIndex = 30, 
        .screenSize = 0, 
        .paletteMode = 0, 
        .priority = 0,
        .baseTile = 0
    }, 
    {
        .bg = 1, 
        .charBaseIndex = 1, 
        .mapBaseIndex = 31, 
        .screenSize = 0, 
        .paletteMode = 0, 
        .priority = 1,
        .baseTile = 0
    }
};

static const struct WindowTemplate sBerryFixWindowTemplates[] = {
    {
        .bg = 0, 
        .tilemapLeft = 3,
        .tilemapTop = 4, 
        .width = 24,
        .height = 2, 
        .paletteNum = 15, 
        .baseBlock = 1
    },
    {
        .bg = 0, 
        .tilemapLeft = 1, 
        .tilemapTop = 11, 
        .width = 28, 
        .height = 8, 
        .paletteNum = 15, 
        .baseBlock = 53
    },
    {
        .bg = 0, 
        .tilemapLeft = 0,  
        .tilemapTop = 8, 
        .width = 30, 
        .height = 2, 
        .paletteNum = 15, 
        .baseBlock = 277
    },
    {
        .bg = 0, 
        .tilemapLeft = 8,  
        .tilemapTop = 0, 
        .width = 14, 
        .height = 2, 
        .paletteNum = 15, 
        .baseBlock = 337
    },
    DUMMY_WIN_TEMPLATE
};

static const u16 sUnknown_08618138[] = {
    0x7fff, 0x7fff, 0x318c, 0x675a,
    0x043c, 0x3aff, 0x0664, 0x4bd2,
    0x6546, 0x7b14, 0x7fff, 0x1084,
    0x56b5, 0x1084, 0, 0
};

static const u8 sBerryProgramTextColors[] = {TEXT_DYNAMIC_COLOR_1, TEXT_DYNAMIC_COLOR_2, TEXT_DYNAMIC_COLOR_3};
static const u8 sGameTitleTextColors[] = { TEXT_COLOR_TRANSPARENT, TEXT_DYNAMIC_COLOR_1, TEXT_DYNAMIC_COLOR_4};

static const u8 *const sBerryProgramTexts[] = {
    sText_EnsureGBAConnectionMatches,
    sText_TurnOffPowerHoldingStartSelect,
    sText_TransmittingPleaseWait,
    sText_PleaseFollowInstructionsOnScreen,
    sText_TransmissionFailureTryAgain,
    sText_BerryProgramWillBeUpdatedPressA
};


static const struct {
    const u32 *gfx;
    const u32 *tilemap;
    const u16 *pltt;
} sBerryFixGraphics[] = {
    {
        gBerryFixGameboy_Gfx,
        gBerryFixGameboy_Tilemap,
        gBerryFixGameboy_Pal
    }, {
        gBerryFixGameboyLogo_Gfx,
        gBerryFixGameboyLogo_Tilemap,
        gBerryFixGameboyLogo_Pal
    }, {
        gBerryFixGbaTransfer_Gfx,
        gBerryFixGbaTransfer_Tilemap,
        gBerryFixGbaTransfer_Pal
    }, {
        gBerryFixGbaTransferHighlight_Gfx,
        gBerryFixGbaTransferHighlight_Tilemap,
        gBerryFixGbaTransferHighlight_Pal
    }, {
        gBerryFixGbaTransferError_Gfx,
        gBerryFixGbaTransferError_Tilemap,
        gBerryFixGbaTransferError_Pal
    }, {
        gBerryFixWindow_Gfx,
        gBerryFixWindow_Tilemap,
        gBerryFixWindow_Pal
    },
};

extern const u8 gMultiBootProgram_BerryGlitchFix_Start[0x3BF4];
extern const u8 gMultiBootProgram_BerryGlitchFix_End[];

// .text

void CB2_InitBerryFixProgram(void)
{
    DisableInterrupts(0xFFFF); // all
    EnableInterrupts(INTR_FLAG_VBLANK);
    m4aSoundVSyncOff();
    SetVBlankCallback(NULL);
    ResetSpriteData();
    ResetTasks();
    ScanlineEffect_Stop();
    SetGpuReg(REG_OFFSET_DISPCNT, 0);
    berry_fix_mb_manager = AllocZeroed(0x50);
    berry_fix_mb_manager->state = 0;
    berry_fix_mb_manager->unk1 = 6;
    SetMainCallback2(berry_fix_main);
}

static void berry_fix_main(void)
{
    switch (berry_fix_mb_manager->state)
    {
        case 0:
            berry_fix_gpu_set();
            berry_fix_mb_manager->state = 1;
            break;
        case 1:
            if (berry_fix_text_update(5) == 5 && (JOY_NEW(A_BUTTON)))
            {
                berry_fix_mb_manager->state = 2;
            }
            break;
        case 2:
            if (berry_fix_text_update(0) == 0 && (JOY_NEW(A_BUTTON)))
            {
                berry_fix_mb_manager->state = 3;
            }
            break;
        case 3:
            if (berry_fix_text_update(1) == 1)
            {
                berry_fix_mb_manager->mb.masterp = gMultiBootProgram_BerryGlitchFix_Start;
                berry_fix_mb_manager->mb.server_type = 0;
                MultiBootInit(&berry_fix_mb_manager->mb);
                berry_fix_mb_manager->unk2 = 0;
                berry_fix_mb_manager->state = 4;
            }
            break;
        case 4:
            MultiBootMain(&berry_fix_mb_manager->mb);
            if (berry_fix_mb_manager->mb.probe_count != 0 || (!(berry_fix_mb_manager->mb.response_bit & 2) || !(berry_fix_mb_manager->mb.client_bit & 2)))
            {
                berry_fix_mb_manager->unk2 = 0;
            }
            else if (++ berry_fix_mb_manager->unk2 > 180)
            {
                MultiBootStartMaster(&berry_fix_mb_manager->mb, gMultiBootProgram_BerryGlitchFix_Start + ROM_HEADER_SIZE, (u32)(gMultiBootProgram_BerryGlitchFix_End - (gMultiBootProgram_BerryGlitchFix_Start + ROM_HEADER_SIZE)), 4, 1);
                berry_fix_mb_manager->state = 5;
            }
            break;
        case 5:
            if (berry_fix_text_update(2) == 2) {
                MultiBootMain(&berry_fix_mb_manager->mb);
                if (MultiBootCheckComplete(&berry_fix_mb_manager->mb)) {
                    berry_fix_mb_manager->state = 6;
                }
                else if (!(berry_fix_mb_manager->mb.client_bit & 2)) {
                    berry_fix_mb_manager->state = 7;
                }
            }
            break;
        case 6:
            if (berry_fix_text_update(3) == 3 && JOY_NEW(A_BUTTON))
            {
                DoSoftReset();
            }
            break;
        case 7:
            if (berry_fix_text_update(4) == 4 && JOY_NEW(A_BUTTON))
            {
                berry_fix_mb_manager->state = 1;
            }
            break;
    }
}

static void berry_fix_gpu_set(void)
{
    s32 width, left;

    SetGpuReg(REG_OFFSET_BG0CNT, 0);
    SetGpuReg(REG_OFFSET_BG1CNT, 0);
    SetGpuReg(REG_OFFSET_BG0HOFS, 0);
    SetGpuReg(REG_OFFSET_BG0VOFS, 0);
    SetGpuReg(REG_OFFSET_BG1HOFS, 0);
    SetGpuReg(REG_OFFSET_BG1VOFS, 0);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);

    DmaFill32(3, 0, VRAM, VRAM_SIZE);
    DmaFill32(3, 0, OAM, OAM_SIZE);
    DmaFill32(3, 0, PLTT, PLTT_SIZE);
    ResetBgsAndClearDma3BusyFlags(0);

    InitBgsFromTemplates(0, sBerryFixBgTemplates, ARRAY_COUNT(sBerryFixBgTemplates));
    ChangeBgX(0, 0, 0);
    ChangeBgY(0, 0, 0);
    ChangeBgX(1, 0, 0);
    ChangeBgY(1, 0, 0);
    InitWindows(sBerryFixWindowTemplates);
    DeactivateAllTextPrinters();

    DmaCopy32(3, sUnknown_08618138, BG_PLTT + 0x1E0, 0x20);
    SetGpuReg(REG_OFFSET_DISPCNT, DISPCNT_OBJ_1D_MAP);
    FillWindowPixelBuffer(2, PIXEL_FILL(0));
    FillWindowPixelBuffer(3, PIXEL_FILL(0));
    FillWindowPixelBuffer(0, PIXEL_FILL(0xA));

    width = GetStringWidth(0, sText_Emerald, 0);
    left = (0x78 - width) / 2;
    AddTextPrinterParameterized3(2, 0, left, 4, sGameTitleTextColors, TEXT_SPEED_FF, sText_Emerald);

    width = GetStringWidth(0, sText_RubySapphire, 0);
    left = (0x78 - width + 1) / 2 + 0x78;
    AddTextPrinterParameterized3(2, 0, left, 4, sGameTitleTextColors, TEXT_SPEED_FF, sText_RubySapphire);

    width = GetStringWidth(0, sText_RubySapphire, 0);
    left = (0x68 - width) / 2;
    AddTextPrinterParameterized3(3, 0, left, 0, sGameTitleTextColors, TEXT_SPEED_FF, sText_RubySapphire);

    width = GetStringWidth(BERRY_FIX_TEXT_FONT, sText_BerryProgramUpdate, 0);
    left = (0xC0 - width) / 2;
    AddTextPrinterParameterized3(0, BERRY_FIX_TEXT_FONT, left, 1, sBerryProgramTextColors, TEXT_SPEED_FF, sText_BerryProgramUpdate);

    CopyWindowToVram(2, 2);
    CopyWindowToVram(3, 2);
    CopyWindowToVram(0, 2);
}

static int berry_fix_text_update(int checkval)
{
    if (berry_fix_mb_manager->unk1 == checkval)
    {
        return checkval;
    }
    if (berry_fix_mb_manager->unk1 == 6)
    {
        berry_fix_text_print(checkval);
        berry_fix_mb_manager->unk1 = checkval;
    }
    else
    {
        berry_fix_bg_hide();
        berry_fix_mb_manager->unk1 = 6;
    }
    return berry_fix_mb_manager->unk1;
}

static void berry_fix_text_print(int scene)
{
    FillBgTilemapBufferRect_Palette0(0, 0, 0, 0, 32, 32);
    FillWindowPixelBuffer(1, PIXEL_FILL(0xA));
    AddTextPrinterParameterized3(1, BERRY_FIX_TEXT_FONT, 0, 0, sBerryProgramTextColors, -1, sBerryProgramTexts[scene]);
    PutWindowTilemap(1);
    CopyWindowToVram(1, 2);
    switch (scene)
    {
        case 0:
        case 2:
        case 3:
        case 4:
            PutWindowTilemap(2);
            break;
        case 1:
            PutWindowTilemap(3);
            break;
        case 5:
            PutWindowTilemap(0);
            break;
    }
    CopyBgTilemapBufferToVram(0);
    LZ77UnCompVram(sBerryFixGraphics[scene].gfx, (void *)BG_CHAR_ADDR(1));
    LZ77UnCompVram(sBerryFixGraphics[scene].tilemap, (void *)BG_SCREEN_ADDR(31));
    CpuCopy32(sBerryFixGraphics[scene].pltt, (void *)BG_PLTT, 0x100);
    ShowBg(0);
    ShowBg(1);
}

static void berry_fix_bg_hide(void)
{
    HideBg(0);
    HideBg(1);
}
