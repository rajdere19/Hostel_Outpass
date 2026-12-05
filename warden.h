#ifndef WARDEN_H
#define WARDEN_H

#include "user.h"
class Warden : public User
{
public:
    Warden(const QString &username = "warden", const QString &password = "warden123");
    QString displayRole() const override;
};
#endif
