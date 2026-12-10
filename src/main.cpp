#include "pch.h"
#include "GateAudit.h"
#include "Settings.h"

namespace
{
    // The player changed race. Only the player matters, so filter in the sink and act on a task.
    class RaceSink final : public RE::BSTEventSink<RE::TESSwitchRaceCompleteEvent>
    {
    public:
        static RaceSink* GetSingleton()
        {
            static RaceSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESSwitchRaceCompleteEvent* a_event,
            RE::BSTEventSource<RE::TESSwitchRaceCompleteEvent>*) override
        {
            if (a_event == nullptr || a_event->subject == nullptr) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto* player = static_cast<const RE::TESObjectREFR*>(RE::PlayerCharacter::GetSingleton());
            if (player != nullptr && a_event->subject.get() == player) {
                SKSE::GetTaskInterface()->AddTask([]() { Gate::Audit("raceSwitch"sv); });
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    // The player cast something. We only care about Growl's Beast Form power.
    class CastSink final : public RE::BSTEventSink<RE::TESSpellCastEvent>
    {
    public:
        static CastSink* GetSingleton()
        {
            static CastSink singleton;
            return &singleton;
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESSpellCastEvent* a_event,
            RE::BSTEventSource<RE::TESSpellCastEvent>*) override
        {
            if (a_event == nullptr || a_event->object == nullptr) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto* player = static_cast<const RE::TESObjectREFR*>(RE::PlayerCharacter::GetSingleton());
            if (player == nullptr || a_event->object.get() != player) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto cast = a_event->spell;
            SKSE::GetTaskInterface()->AddTask([cast]() {
                if (Gate::IsBeastFormSpell(cast)) {
                    Gate::Audit("beastFormCast"sv);
                }
            });
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    void OnMessage(SKSE::MessagingInterface::Message* a_msg)
    {
        if (a_msg == nullptr) {
            return;
        }

        switch (a_msg->type) {
        case SKSE::MessagingInterface::kDataLoaded:
            {
                Settings::Load();
                const bool ready = Gate::Init();
                if (ready) {
                    Gate::Sync();
                }

                if (auto* holder = RE::ScriptEventSourceHolder::GetSingleton()) {
                    holder->AddEventSink<RE::TESSpellCastEvent>(CastSink::GetSingleton());
                    holder->AddEventSink<RE::TESSwitchRaceCompleteEvent>(RaceSink::GetSingleton());
                    logger::info("[init] sinks installed");
                } else {
                    logger::error("[init] no ScriptEventSourceHolder, no audit on cast");
                }
                break;
            }
        case SKSE::MessagingInterface::kPostLoadGame:
            {
                // The record survives a load, but re-read it so the log states what is live now.
                Settings::Load();
                if (Gate::Init()) {
                    Gate::Sync();
                    Gate::Audit("postLoadGame"sv);
                }
                break;
            }
        default:
            break;
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    SKSE::Init(a_skse);
    logger::info("Growl_transformFix 0.1.0 loading");

    auto* messaging = SKSE::GetMessagingInterface();
    if (messaging == nullptr || !messaging->RegisterListener("SKSE", OnMessage)) {
        logger::error("messaging registration failed");
        return false;
    }
    return true;
}