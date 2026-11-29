module;

#include <common.hxx>

export module invertlookx;

import common;
import comvars;
import settings;

// Horizontal look inversion for the controller (MISC.InvertLookX). The game only inverts the vertical axis.
// Every CControl input record keeps an XOR byte at +4 that readers apply to the current value at +6 and the
// previous one at +7 (see autoladder.ixx, airborneragdoll.ixx). Flipping that byte mirrors the stick around its
// centre for every camera that reads this input.
// Only the stick's record is flipped. The look left/right accessor can also hand out another record (+0x2C28),
// which rests at an end of its range: flipped, it reads as a full right turn and wins over the stick.
class InvertLookX
{
    static inline ptrdiff_t offset = 0;
    static inline uintptr_t lastControl = 0;
    static inline uint8_t base = 0;     // the game's own XOR byte
    static inline uint8_t written = 0;  // what was last written there
    static inline bool known = false;

    static void Process()
    {
        if (!offset)
            return;

        const auto ped = CPlayer::getLocalPlayerPed();
        const auto control = ped ? CPlayerPed::GetControlFromPlayer(ped) : 0;
        if (!control)
            return;

        if (control != lastControl)
        {
            known = false;
            lastControl = control;
        }

        static auto invert = FusionFixSettings.GetRef("PREF_INVERTLOOKX");
        auto& xorByte = *reinterpret_cast<uint8_t*>(control + offset + 4);
        // First sight, or the game wrote its own value since (remapping): that is the base now
        if (!known || xorByte != written)
        {
            base = xorByte;
            known = true;
        }
        written = invert->get() ? static_cast<uint8_t>(base ^ 0xFF) : base;
        xorByte = written;
    }

public:
    InvertLookX()
    {
        FusionFix::onInitEvent() += []()
        {
            // CControl::GetPedAimWeaponLeftRight (guidedladdercam.ixx): the stick's record offset is at byte 23 in both
            // layouts. The offsets stay in the pattern: the look up/down accessor has the same shape.
            auto pattern = hook::pattern("83 3D ? ? ? ? 00 56 8B F1 74 08 8D 86 28 2C 00 00 5E C3 57 8D BE 98 27 00 00 57 E8");
            if (pattern.empty()) // 1.0.7.0, 1.0.8.0, 1.1.2.0, 1.1.3.0
                pattern = hook::pattern("83 3D ? ? ? ? 00 57 8B F9 74 08 8D 87 28 2C 00 00 5F C3 56 8D B7 98 27 00 00");
            if (pattern.empty() || !CPlayer::getLocalPlayerPed || !CPlayerPed::GetControlFromPlayer)
                return;

            offset = *pattern.get_first<int32_t>(23);
            FusionFix::onGameProcessEvent() += Process;
        };
    }
} InvertLookX;
