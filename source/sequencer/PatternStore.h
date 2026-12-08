#pragma once

#include <atomic>
#include <memory>
#include <mutex>
#include <vector>
#include "sequencer/Pattern.h"

namespace wavelead
{
    // Troca de snapshots imutáveis do pattern entre a GUI e a audio thread.
    //
    // - publish()/get(): qualquer thread, EXCETO a de áudio (usam mutex e alocação).
    // - acquire(): somente a audio thread; lock-free e sem alocação.
    //
    // Proteção por "hazard pointer": a audio thread anuncia em `inUse` o snapshot que
    // vai ler e confirma que ele ainda é o mais recente. A GUI só libera snapshots
    // que não são nem o mais recente nem o anunciado em `inUse`.
    class PatternStore
    {
    public:
        explicit PatternStore (Pattern initial = {}) { publish (std::move (initial)); }

        void publish (Pattern pattern)
        {
            std::lock_guard lock (mutex);

            auto snapshot = std::make_shared<const Pattern> (std::move (pattern));
            retained.push_back (snapshot);
            current = snapshot;
            latest.store (snapshot.get());
            version.fetch_add (1);

            const Pattern* busy = inUse.load();
            std::erase_if (retained, [&] (const auto& p) { return p.get() != latest.load() && p.get() != busy; });
        }

        std::shared_ptr<const Pattern> get() const
        {
            std::lock_guard lock (mutex);
            return current;
        }

        std::uint64_t getVersion() const noexcept { return version.load(); }

        // Audio thread: o ponteiro é válido até a próxima chamada de acquire().
        const Pattern* acquire() noexcept
        {
            const Pattern* p = nullptr;
            do
            {
                p = latest.load();
                inUse.store (p);
            } while (p != latest.load());

            return p;
        }

    private:
        mutable std::mutex mutex;
        std::vector<std::shared_ptr<const Pattern>> retained;
        std::shared_ptr<const Pattern> current;
        std::atomic<const Pattern*> latest { nullptr };
        std::atomic<const Pattern*> inUse { nullptr };
        std::atomic<std::uint64_t> version { 0 };
    };
}
