#include "mockfile.h"

MockFile::MockFile(const QString &content) : _content(content) { }

bool MockFile::hasString(const QString &searchString) {
    return _content.contains(searchString);
}
