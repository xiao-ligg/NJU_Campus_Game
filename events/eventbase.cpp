#include "eventbase.h"

EventBase::EventBase(QObject* parent)
    : QObject(parent)
    , m_mapEvent(nullptr)
{
}

