#pragma once

#include "../Base/IReadArchive.h"
#include "../Base/IWriteArchive.h"

#include <concepts>
#include <functional>
#include <memory>
#include <utility>

namespace Serialization::Archive {
    class ArchiveFactory {
    private:
        std::function<std::unique_ptr<IReadArchive>()> readArchiveCreator;
        std::function<std::unique_ptr<IWriteArchive>()> writeArchiveCreator;

    public:
        template<typename T, typename... Args>
            requires (std::derived_from<T, IReadArchive> && std::constructible_from<T, Args...>)
        void SetReadArchive(Args&&... args) {
            readArchiveCreator = [...captured = std::forward<Args>(args)]() -> std::unique_ptr<IReadArchive> {
                return std::make_unique<T>(captured...);
            };
        }

        template<typename T, typename... Args>
            requires (std::derived_from<T, IWriteArchive> && std::constructible_from<T, Args...>)
        void SetWriteArchive(Args&&... args) {
            writeArchiveCreator = [...captured = std::forward<Args>(args)]() -> std::unique_ptr<IWriteArchive> {
                return std::make_unique<T>(captured...);
            };
        }

        [[nodiscard]] std::unique_ptr<IReadArchive> CreateReadArchive() const {
            return readArchiveCreator ? readArchiveCreator() : nullptr;
        }

        [[nodiscard]] std::unique_ptr<IWriteArchive> CreateWriteArchive() const {
            return writeArchiveCreator ? writeArchiveCreator() : nullptr;
        }
    };
}