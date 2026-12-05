#include "warden.h"
Warden::Warden(const QString &username, const QString &password) : User(username, password) {}
QString Warden::displayRole() const { return "Warden"; }
