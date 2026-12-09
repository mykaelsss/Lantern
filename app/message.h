#pragma once
#include <QString>
#include <optional>

enum class Role { kUser, kAssistant, kSystem };

namespace role {
QString ToString(Role role);
Role FromString(const QString &role);
} // namespace role

class Message {
public:
  Message(Role role, QString content, std::optional<qint64> id = std::nullopt);

  Role GetRole() const { return role_; }
  QString GetContent() const { return content_; }
  std::optional<qint64> GetId() const { return id_; }

private:
  Role role_;
  QString content_;
  std::optional<qint64> id_;
};
