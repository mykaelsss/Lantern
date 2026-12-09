#pragma once
#include "chat.h"
#include "message.h"
#include <QString>
#include <optional>
#include <stdexcept>
#include <vector>

class DatabaseError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

class Database {
public:
  Database();
  Database(const Database &) = delete;
  Database &operator=(const Database &) = delete;

  qint64 CreateChat(const QString &title);
  void UpdateChat(qint64 id, const QString &title);
  void DeleteChat(qint64 id);
  std::optional<Chat> GetChat(qint64 id);
  std::vector<Chat> GetChats();

  qint64 CreateMessage(qint64 chat_id, const Message &message);
  void UpdateMessage(qint64 id, const QString &content);
  std::vector<Message> GetMessages(qint64 chat_id);

  std::optional<QString> GetSetting(const QString &key);
  void SetSetting(const QString &key, const QString &value); // adds or replaces
};
