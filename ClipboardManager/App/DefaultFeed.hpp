#pragma once
#include <QString>

// Default update feed. ClipDeck ships without a release server: the feed is
// opt-in and entered by the user in Settings (see README "Updates"), so the
// default is empty. A build may supply one via APP_SUITE_FEED, the define the
// sibling apps' xmake.lua files set from GITHUB_REPOSITORY.
inline QString appSuiteDefaultFeed() {
#ifdef APP_SUITE_FEED
    return QStringLiteral(APP_SUITE_FEED);
#else
    return QString();
#endif
}
