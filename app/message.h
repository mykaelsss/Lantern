#pragma once
#include <QString>
#include <optional>

// Who wrote a message, in the roles llama-server's chat API uses.
enum class Role { kUser, kAssistant, kSystem };

// Converts to and from the strings the chat API and the database use
// ("user", "assistant", "system").
namespace role {
QString ToString(Role role);
// Throws std::invalid_argument for any other string.
Role FromString(const QString &role);
} // namespace role

// One message in a chat.
class Message {
public:
  Message(Role role, QString content, std::optional<qint64> id = std::nullopt);

  Role GetRole() const { return role_; }
  QString GetContent() const { return content_; }
  std::optional<qint64> GetId() const { return id_; }

private:
  Role role_;
  QString content_;
  // The row's id in the messages table. Only set on messages loaded from
  // the database.
  std::optional<qint64> id_;
};
