// EA online SDK: the messages of the Xbox Live sign-in (q27x). A file without functions: its table and its strings, .rdata 0x36EEE8-0x36F223, stand
// in front of those of xluserxbox.cpp.
#include "eaonline/onlinemessage.h"

extern "C" {

// DATA: 0x0036EEE8 _XlUserDefaultConfig
const OnlineMessageT XlUserDefaultConfig[9] =
{
    { 2, "Cannot Connect", "Your Xbox console cannot connect to Xbox Live.", "" },
    { 2, "Update Required", "A required update is available for the Xbox Live service.",
      "You cannot connect to Xbox Live until the update is installed." },
    { 2, "Cannot Connect", "The Xbox Live service is busy.", "" },
    { 1, "Important Message", "You have an important message from Xbox Live.", "" },
    { 2, "New Message", "You have a new Xbox Live message.", "" },
    { 2, "Account Error", "This account is not current.", "You can choose to update the account in Account Recovery or cancel." },
    { 1, "Incorrect Pass Code", "The Pass Code you entered is incorrect.", "" },
    { 1, "Sign in Error", "You were signed out of Xbox Live because another player signed in using your account.", "" },
    { 1, "Error Loading", "Unable to load Gamertags.", "" },
};

}
