#include "pch.h"
#include "GateAudit.h"
#include "Settings.h"

namespace
{
    constexpr std::string_view kGrowlPlugin{ "Growl - Werebeasts of Skyrim.esp"sv };
    constexpr std::string_view kVanillaPlugin{ "Skyrim.esm"sv };
    constexpr std::string_view kDawnguardPlugin{ "Dawnguard.esm"sv };

    // Local form IDs as stored in the plugin files.
    //
    // LookupForm(a_localFormID, a_modName) does not mask: NG's LookupFormID computes
    // (compileIndex << 24) + a_localFormID, so the ID passed here must NOT carry a load index.
    // Growl's own records are stored in the file with 0x04 already in the high byte, so the
    // 0x04 has to be stripped before the lookup or the addition lands in the next index space.
    // Records Growl merely overrides keep the master's 0x00 index, which is why those resolve
    // through Skyrim.esm and report it in the log.
    constexpr RE::FormID kBeastFormEffect{ 0x00092C45 };
    constexpr RE::FormID kBeastFormSpell{ 0x00092C48 };
    constexpr RE::FormID kPlayerWerewolfQuest{ 0x0002BA16 };
    constexpr RE::FormID kVampireLordRace{ 0x0000283A };
    constexpr RE::FormID kVampireKeyword{ 0x000A82BB };
    constexpr RE::FormID kCooldownEffect{ 0x0013A7D6 };  // 0x0413A7D6 in the file, index stripped

    struct Resolved
    {
        RE::EffectSetting* effect{};
        RE::EffectSetting* cooldown{};
        RE::SpellItem*     spell{};
        RE::TESRace*       vlRace{};
        RE::BGSKeyword*    vampKeyword{};
        RE::TESQuest*      quest{};
    };

    Resolved                g_forms;
    std::vector<Gate::Item> g_gates;
    bool                    g_relaxed{ false };

    template <class T>
    T* LookupFrom(RE::FormID a_local, std::string_view a_plugin, std::string_view a_what)
    {
        auto* handler = RE::TESDataHandler::GetSingleton();
        if (handler == nullptr) {
            return nullptr;
        }
        auto* form = handler->LookupForm(a_local, a_plugin);
        if (form == nullptr) {
            return nullptr;
        }
        auto* typed = form->As<T>();
        logger::info("[init] {:<18} 0x{:08X}  via {}", a_what, a_local, a_plugin);
        return typed;
    }

    template <class T>
    T* LookupEither(RE::FormID a_local, std::string_view a_what)
    {
        if (auto* found = LookupFrom<T>(a_local, kGrowlPlugin, a_what)) {
            return found;
        }
        if (auto* found = LookupFrom<T>(a_local, kVanillaPlugin, a_what)) {
            return found;
        }
        logger::error("[init] {:<18} 0x{:08X}  NOT FOUND", a_what, a_local);
        return nullptr;
    }

    std::string_view FuncName(std::uint16_t a_func)
    {
        using ID = RE::FUNCTION_DATA::FunctionID;
        if (a_func == static_cast<std::uint16_t>(ID::kGetIsRace)) {
            return "GetIsRace"sv;
        }
        if (a_func == static_cast<std::uint16_t>(ID::kHasMagicEffect)) {
            return "HasMagicEffect"sv;
        }
        if (a_func == static_cast<std::uint16_t>(ID::kHasKeyword)) {
            return "HasKeyword"sv;
        }
        if (a_func == static_cast<std::uint16_t>(ID::kHasSpell)) {
            return "HasSpell"sv;
        }
        return "func"sv;
    }

    // params[] hold resolved form pointers at runtime, not FormIDs.
    // Only compare against forms we resolved; never dereference an unknown one.
    std::string MakeLabel(std::uint16_t a_func, void* a_param)
    {
        const auto name = FuncName(a_func);
        std::string arg{ "unknown"s };
        if (a_param == nullptr) {
            arg = "none"s;
        } else if (g_forms.vlRace != nullptr && a_param == static_cast<void*>(g_forms.vlRace)) {
            arg = "DLC1VampireBeastRace"s;
        } else if (g_forms.vampKeyword != nullptr && a_param == static_cast<void*>(g_forms.vampKeyword)) {
            arg = "VampireKeyword"s;
        } else if (g_forms.effect != nullptr && a_param == static_cast<void*>(g_forms.effect)) {
            arg = "thisEffect"s;
        } else if (g_forms.spell != nullptr && a_param == static_cast<void*>(g_forms.spell)) {
            arg = "BeastFormSpell"s;
        } else if (g_forms.cooldown != nullptr && a_param == static_cast<void*>(g_forms.cooldown)) {
            arg = "BeastFormCooldown"s;
        }
        return std::string{ name } + "(" + arg + ")";
    }

    bool IsRelaxableGate(std::uint16_t a_func, void* a_param)
    {
        using ID = RE::FUNCTION_DATA::FunctionID;
        if (a_func == static_cast<std::uint16_t>(ID::kGetIsRace) && g_forms.vlRace != nullptr) {
            return a_param == static_cast<void*>(g_forms.vlRace);
        }
        if (a_func == static_cast<std::uint16_t>(ID::kHasKeyword) && g_forms.vampKeyword != nullptr) {
            return a_param == static_cast<void*>(g_forms.vampKeyword);
        }
        return false;
    }
}

namespace Gate
{
    bool Init()
    {
        // If a previous Init already relaxed the record, put the original opCodes back first.
        // Otherwise the snapshot below would capture the relaxed value as "original" and the
        // revert path would leave the gates relaxed forever.
        if (g_relaxed) {
            for (auto& gate : g_gates) {
                if (gate.relaxable) {
                    gate.node->data.flags.opCode = gate.originalOp;
                }
            }
            g_relaxed = false;
        }

        g_forms = {};
        g_gates.clear();

        g_forms.effect = LookupEither<RE::EffectSetting>(kBeastFormEffect, "BeastForm MGEF"sv);
        g_forms.spell = LookupEither<RE::SpellItem>(kBeastFormSpell, "BeastForm spell"sv);
        g_forms.quest = LookupEither<RE::TESQuest>(kPlayerWerewolfQuest, "Werewolf quest"sv);
        g_forms.vlRace = LookupFrom<RE::TESRace>(kVampireLordRace, kDawnguardPlugin, "VL race"sv);
        g_forms.vampKeyword =
            LookupFrom<RE::BGSKeyword>(kVampireKeyword, kVanillaPlugin, "Vampire keyword"sv);
        g_forms.cooldown = LookupFrom<RE::EffectSetting>(kCooldownEffect, kGrowlPlugin, "cooldown MGEF"sv);

        if (g_forms.effect == nullptr) {
            logger::error("[init] Beast Form effect not resolved, plugin is inert");
            return false;
        }

        for (auto* node = g_forms.effect->conditions.head; node != nullptr; node = node->next) {
            Item item;
            item.node = node;
            item.func = node->data.functionData.function.underlying();
            item.param = node->data.functionData.params[0];
            item.originalOp = node->data.flags.opCode;
            item.label = MakeLabel(item.func, item.param);
            item.relaxable = IsRelaxableGate(item.func, item.param);
            g_gates.push_back(item);
        }

        logger::info("[init] effect 0x{:08X} conditions={}", kBeastFormEffect, g_gates.size());
        for (const auto& gate : g_gates) {
            logger::info("[init]   {:<34} op={}{}", gate.label,
                static_cast<int>(gate.originalOp),
                gate.relaxable ? "   <- relaxable" : "");
        }

        if (g_gates.empty()) {
            logger::error("[init] effect has no conditions, nothing to audit or relax");
            return false;
        }
        return true;
    }

    void Sync()
    {
        if (g_forms.effect == nullptr) {
            return;
        }

        const bool want = Settings::Get().allowVampireTransform.load(std::memory_order_relaxed);
        if (want == g_relaxed) {
            return;
        }

        int changed = 0;
        for (auto& gate : g_gates) {
            if (!gate.relaxable) {
                continue;
            }
            gate.node->data.flags.opCode = want
                                               ? RE::CONDITION_ITEM_DATA::OpCode::kGreaterThanOrEqualTo
                                               : gate.originalOp;
            ++changed;
        }

        g_relaxed = want;
        logger::info("[gate] relaxation {} on {} condition(s)",
            want ? "applied" : "reverted", changed);
    }

    bool IsBeastFormSpell(RE::FormID a_cast)
    {
        return g_forms.spell != nullptr && a_cast == g_forms.spell->GetFormID();
    }
}

namespace Gate
{
    void Audit(std::string_view a_reason)
    {
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (player == nullptr || g_forms.effect == nullptr) {
            return;
        }
        if (Settings::Get().logLevel.load(std::memory_order_relaxed) <= 0) {
            return;
        }

        RE::ConditionCheckParams params(static_cast<RE::TESObjectREFR*>(player), nullptr);

        auto* race = player->GetRace();
        auto* baseObject = player->GetBaseObject();
        auto* npc = baseObject != nullptr ? baseObject->As<RE::TESNPC>() : nullptr;
        auto* baseRace = npc != nullptr ? npc->GetRace() : nullptr;

        const bool inVampireLordRace =
            race != nullptr && g_forms.vlRace != nullptr && race == g_forms.vlRace;
        const bool hasVampireKeyword =
            g_forms.vampKeyword != nullptr && player->HasKeyword(g_forms.vampKeyword);

        bool synced = false;
        player->GetGraphVariableBool(RE::BSFixedString("bIsSynced"), synced);

        std::uint16_t stage = 0;
        bool running = false;
        if (g_forms.quest != nullptr) {
            stage = g_forms.quest->GetCurrentStageID();
            running = g_forms.quest->IsRunning();
        }

        logger::info(
            "[audit] {} race=0x{:08X} base=0x{:08X} vlRace={} vampKw={} synced={} quest={} stage={}",
            a_reason,
            race != nullptr ? race->GetFormID() : 0u,
            baseRace != nullptr ? baseRace->GetFormID() : 0u,
            inVampireLordRace,
            hasVampireKeyword,
            synced,
            running,
            stage);

        int failed = 0;
        std::string blocked;
        for (const auto& gate : g_gates) {
            const bool pass = gate.node->IsTrue(params);
            if (!pass) {
                ++failed;
                if (!blocked.empty()) {
                    blocked += ", ";
                }
                blocked += gate.label;
            }
            logger::info("[audit]   {:<34} {}", gate.label, pass ? "pass" : "FAIL");
        }

        logger::info("[audit] verdict={}",
            failed == 0 ? "allowed"s : ("blocked by "s + blocked));
    }
}
