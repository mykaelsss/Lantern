#include "database.h"
#include "message.h"
#include <QDir>
#include <QSqlDatabase>
#include <QSqlError>
#include <QSqlQuery>
#include <QStandardPaths>
#include <QString>
#include <format>
#include <vector>

namespace {
// Throws the query's last error as a DatabaseError. databaseText() is
// SQLite's own message (e.g. a failed constraint) and is the most useful, but
// it is empty for errors Qt detects itself, so fall back to driverText().
[[noreturn]]
void ThrowDatabaseError(const QSqlQuery &q) {
  QSqlError error{q.lastError()};
  QString message{error.databaseText().isEmpty() ? error.driverText()
                                                 : error.databaseText()};
  throw DatabaseError(message.toStdString());
}

constexpr auto kCreateChats{R"(
  CREATE TABLE IF NOT EXISTS chats (
    id INTEGER PRIMARY KEY,
    title TEXT NOT NULL
  )
)"};
constexpr auto kCreateMessages{R"(
  CREATE TABLE IF NOT EXISTS messages (
    id INTEGER PRIMARY KEY,
    content TEXT NOT NULL,
    role TEXT NOT NULL CHECK (role IN ('user', 'assistant', 'system')),
    chat_id INTEGER NOT NULL REFERENCES chats(id) ON DELETE CASCADE
  )
)"};
constexpr auto kCreateSettings{R"(
  CREATE TABLE IF NOT EXISTS settings (
    key TEXT PRIMARY KEY,
    value TEXT NOT NULL
  )
)"};

constexpr auto kCreateChat{R"(
  INSERT INTO chats (title) VALUES (:title)
)"};
constexpr auto kUpdateChat{R"(
  UPDATE chats
  SET title = :title
  WHERE id = :id
)"};
constexpr auto kDeleteChat{R"(
  DELETE FROM chats
  WHERE id = :id
)"};
constexpr auto kSelectChat{R"(
  SELECT id, title FROM chats
  WHERE id = :id
)"};
constexpr auto kSelectChats{R"(
  SELECT id, title FROM chats
  ORDER BY id DESC
)"};

constexpr auto kCreateMessage{R"(
  INSERT INTO messages (content, role, chat_id) VALUES (:content, :role, :chat_id)
)"};
constexpr auto kUpdateMessage{R"(
  UPDATE messages
  SET content = :content
  WHERE id = :id
)"};
constexpr auto kSelectMessages{R"(
  SELECT id, role, content FROM messages
  WHERE chat_id = :chat_id
  ORDER BY id
)"};

constexpr auto kSelectSetting{R"(
  SELECT value FROM settings
  WHERE key = :key
)"};
// Upsert: inserts the key, or replaces its value if it already exists.
// `excluded` is SQLite's name for the row that failed to insert.
constexpr auto kSetSetting{R"(
  INSERT INTO settings (key, value) VALUES (:key, :value)
  ON CONFLICT (key) DO UPDATE SET value = excluded.value
)"};
} // namespace

Database::Database() {
  QString dir{
      QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)};
  if (!QDir().mkpath(dir)) {
    throw DatabaseError(
        std::format("could not create folder: {}", dir.toStdString()));
  }

  // Qt keeps connections in a global registry, so only register the default
  // connection the first time.
  if (!QSqlDatabase::contains()) {
    QSqlDatabase db{QSqlDatabase::addDatabase("QSQLITE")};
    db.setDatabaseName(QDir(dir).filePath("lantern.db"));
  }

  // database() also opens the connection, creating the file if it is missing.
  QSqlDatabase db{QSqlDatabase::database()};
  if (!db.isOpen()) {
    throw DatabaseError(db.lastError().text().toStdString());
  }

  // Runs one SQL statement on the default connection, throwing on failure.
  QSqlQuery query;
  auto run{[&query](const QString &sql) {
    if (!query.exec(sql)) {
      ThrowDatabaseError(query);
    }
  }};

  // SQLite ignores foreign keys unless this is turned on for each connection.
  // Without it, deleting a chat would not cascade to its messages.
  run("PRAGMA foreign_keys = ON");
  run(kCreateChats);
  run(kCreateMessages);
  run(kCreateSettings);
}

qint64 Database::CreateChat(const QString &title) {
  QSqlQuery query;
  if (!query.prepare(kCreateChat)) {
    ThrowDatabaseError(query);
  }
  query.bindValue(":title", title);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  return query.lastInsertId().toLongLong();
}

void Database::UpdateChat(qint64 id, const QString &title) {
  QSqlQuery query;
  if (!query.prepare(kUpdateChat)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":id", id);
  query.bindValue(":title", title);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  if (query.numRowsAffected() == 0) {
    throw DatabaseError(std::format("no chat with id {}", id));
  }
}

void Database::DeleteChat(qint64 id) {
  QSqlQuery query;
  if (!query.prepare(kDeleteChat)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":id", id);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  if (query.numRowsAffected() == 0) {
    throw DatabaseError(std::format("no chat with id {}", id));
  }
}

std::optional<Chat> Database::GetChat(qint64 id) {
  QSqlQuery query;
  if (!query.prepare(kSelectChat)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":id", id);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  if (!query.next()) {
    return std::nullopt;
  }

  return Chat{query.value(0).toLongLong(), query.value(1).toString()};
}

std::vector<Chat> Database::GetChats() {
  QSqlQuery query;
  if (!query.prepare(kSelectChats)) {
    ThrowDatabaseError(query);
  }

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }
  std::vector<Chat> chats;
  while (query.next()) {
    chats.push_back(
        Chat{query.value(0).toLongLong(), query.value(1).toString()});
  }

  return chats;
}

qint64 Database::CreateMessage(qint64 chat_id, const Message &message) {
  QSqlQuery query;
  if (!query.prepare(kCreateMessage)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":content", message.GetContent());
  query.bindValue(":role", role::ToString(message.GetRole()));
  query.bindValue(":chat_id", chat_id);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  return query.lastInsertId().toLongLong();
}

void Database::UpdateMessage(qint64 id, const QString &content) {
  QSqlQuery query;
  if (!query.prepare(kUpdateMessage)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":id", id);
  query.bindValue(":content", content);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  if (query.numRowsAffected() == 0) {
    throw DatabaseError(std::format("no message with id {}", id));
  }
}

std::vector<Message> Database::GetMessages(qint64 chat_id) {
  QSqlQuery query;
  if (!query.prepare(kSelectMessages)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":chat_id", chat_id);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  std::vector<Message> messages;

  while (query.next()) {
    messages.emplace_back(role::FromString(query.value(1).toString()),
                          query.value(2).toString(),
                          query.value(0).toLongLong());
  }

  return messages;
}

std::optional<QString> Database::GetSetting(const QString &key) {
  QSqlQuery query;
  if (!query.prepare(kSelectSetting)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":key", key);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }

  if (!query.next()) {
    return std::nullopt;
  }

  return query.value(0).toString();
}

void Database::SetSetting(const QString &key, const QString &value) {
  QSqlQuery query;
  if (!query.prepare(kSetSetting)) {
    ThrowDatabaseError(query);
  }

  query.bindValue(":key", key);
  query.bindValue(":value", value);

  if (!query.exec()) {
    ThrowDatabaseError(query);
  }
}
