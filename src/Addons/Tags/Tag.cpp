#include "Addons/Tags/Tag.h"

#include "Addons/Tags/TagLibrary.h"

Tag::Tag(const TagLibrary& newTag) : tag(newTag) {}

const TagLibrary& Tag::GetTag() const { return tag; }
void Tag::SetTag(const TagLibrary& newTag) { tag = newTag; }