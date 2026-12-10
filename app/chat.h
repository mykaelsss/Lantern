#pragma once
#include <QString>

// One conversation, as stored in the chats table.
struct Chat {
  qint64 id{0}; // The row's id in the chats table
  QString title; // Shown in the sidebar: the start of the first message
};
