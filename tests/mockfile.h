#pragma once

#include <QString>

class MockFile
{
public:
    MockFile(const QString& content);
    bool hasString(const QString& searchString);

private:
    QString _content = "";
};
