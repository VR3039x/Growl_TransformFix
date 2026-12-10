#pragma once

namespace Gate
{
    // One entry per CTDA found on Growl's Beast Form effect.
    struct Item
    {
        RE::TESConditionItem*           node{ nullptr };
        std::uint16_t                   func{ 0 };
        void*                           param{ nullptr };
        RE::CONDITION_ITEM_DATA::OpCode originalOp{ RE::CONDITION_ITEM_DATA::OpCode::kEqualTo };
        bool                            relaxable{ false };
        std::string                     label;
    };

    // Resolves the forms, snapshots the condition chain, logs the init block.
    // Safe to call again after a load; it rebuilds from the live record.
    bool Init();

    // Reads the INI switch and applies or reverts the opCode change. Idempotent.
    void Sync();

    // Evaluates every gate against the player and logs one block. Read only.
    void Audit(std::string_view a_reason);

    // True when a cast FormID is Growl's Beast Form power.
    bool IsBeastFormSpell(RE::FormID a_cast);
}