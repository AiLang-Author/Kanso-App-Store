#pragma once
#include <QDomDocument>
#include <QDomElement>
class AlkDomDocument : public QDomDocument {
public:
    using QDomDocument::QDomDocument;
};
class AlkDomElement : public QDomElement {
public:
    using QDomElement::QDomElement;
    AlkDomElement() = default;
    AlkDomElement(const QDomElement& e) : QDomElement(e) {}
};
