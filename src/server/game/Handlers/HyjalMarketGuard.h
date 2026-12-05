#ifndef HYJAL_MARKET_GUARD_H
#define HYJAL_MARKET_GUARD_H
#include "DatabaseEnv.h"
#include "ObjectGuid.h"
namespace HyjalMarketGuard
{
inline bool Locked(ObjectGuid const& guid)
{
 auto result=CharacterDatabase.PQuery("SELECT EXISTS(SELECT 1 FROM hyjal_market_lock WHERE guid={})",guid.GetCounter());
 return !result || (*result)[0].GetBool(); // Fail closed if the lock service cannot be read.
}
}
#endif
