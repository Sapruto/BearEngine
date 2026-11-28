#pragma once

namespace General::Ordering {
    template<typename IdentifierT>
    class Orderable {
    public:
        virtual ~Orderable() = default;
        virtual IdentifierT GetIdentifier() const = 0;
    };
}