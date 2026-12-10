#pragma once
#include "chat.h"
#include "message.h"
#include <QString>
#include <optional>
#include <stdexcept>
#include <vector>

// Thrown when a database operation fails. what() holds SQLite's message.
class DatabaseError : public std::runtime_error {
public:
  using std::runtime_error::runtime_error;
};

// Saves chats, messages and settings in a SQLite file (lantern.db) in the
// app's data folder. Every method throws DatabaseError if the query fails.
class Database {
public:
  // Creates the data folder, opens the file and creates any missing tables.
  Database();
  // Every instance would share Qt's one default connection, so copies are
  // disallowed to keep a single owner.
  Database(const Database &) = delete;
  Database &operator=(const Database &) = delete;

  // Returns the new chat's id.
  qint64 CreateChat(const QString &title);
  // Also throws DatabaseError if no chat has this id.
  void UpdateChat(qint64 id, const QString &title);
  // Also deletes the chat's messages. Throws DatabaseError if no chat has
  // this id.
  void DeleteChat(qint64 id);
  // Empty if no chat has this id.
  std::optional<Chat> GetChat(qint64 id);
  // Newest first, the order the sidebar shows them in.
  std::vector<Chat> GetChats();

  // Returns the new message's id. message.GetId() is ignored.
  qint64 CreateMessage(qint64 chat_id, const Message &message);
  // Also throws DatabaseError if no message has this id.
  void UpdateMessage(qint64 id, const QString &content);
  // Oldest first, the order they were sent in.
  std::vector<Message> GetMessages(qint64 chat_id);

  // Empty if the setting was never saved.
  std::optional<QString> GetSetting(const QString &key);
  void SetSetting(const QString &key, const QString &value); // adds or replaces
};
