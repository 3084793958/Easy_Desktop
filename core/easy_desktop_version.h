#ifndef EASY_DESKTOP_VERSION_H
#define EASY_DESKTOP_VERSION_H

#include "interfaces/easy_desktop_class.h"

namespace Easy_Desktop_Version
{
    inline P_Version easy_desktop_version()
    {
        return P_Version{1, 2, 1};
    }

    inline QString AKA_name()
    {
        return QStringLiteral("d26.10.17");
    }
}

#endif // EASY_DESKTOP_VERSION_H
