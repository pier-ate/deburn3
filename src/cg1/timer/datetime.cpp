// Seconds since 2000 to a date, a date to local time (CDateTime), the console's language, and the texts of UPnP code that is not
// in the game.
#include "core/consts/barrier.h"

const float krTickRange = 4294967300.0f;                                // 2^32; must stand in front of the maths constants

#include "core/consts/mathconsts.h"
#include <xtl.h>
#include "cg1/raceclock.h"

// Where the file reads it is not known. Like the headers' inline functions this one only keeps it in the file.
inline float UnplacedConstants542(float r) { return r * krTickRange; }

// The texts of the UPnP code this file also held: it asks the router for a UDP port mapping, so that other players can reach the console. The
// code is not in the game, only these named texts are; nothing reads them. "User-Agent: PS2": they came from the PlayStation 2 build.
#define UPNP_ENVELOPE "<?xml version=\"1.0\"?>\r\n<SOAP-ENV:Envelope xmlns:SOAP-ENV=\"http://schemas.xmlsoap.org/soap/envelope/\" " \
                      "SOAP-ENV:encodingStyle=\"http://schemas.xmlsoap.org/soap/encoding/\"><SOAP-ENV:Body>"
#define UPNP_TYPE(t) " xmlns:dt=\"urn:schemas-microsoft-com:datatypes\" dt:dt=\"" t "\">"
#define UPNP_NO_CACHE "Connection: Keep-Alive\r\nCache-Control: no-cache\r\n\r\n"
#define UPNP_POST_HEADER " HTTP/1.1\r\nContent-Type: text/xml; charset=\"utf-8\"\r\nSOAPAction: \""
extern const float kUpnpTimeout = 15.0f;                 // 0x003A6A6C
extern const char kUpnpTestAddress[] = "81.6.198.229";   // 0x003A6A70
extern const char kUpnpMulticastAddress[] = "239.255.255.250"; // 0x003A6A80
extern const float kUpnpRetrySeconds = 60.0f;            // 0x003A6A90
extern const char kUpnpSearch[] =                        // 0x003A6A98
    "M-SEARCH * HTTP/1.1\r\nHost:239.255.255.250:1900\r\nST:urn:schemas-upnp-org:device:WANConnectionDevice:1\r\nMan:\"ssdp:discover\"\r\n"
    "MX:3\r\n\r\n";
extern const char kUpnpGet[] = "GET ";                   // 0x003A6B1C
extern const char kUpnpGetHeader[] = " HTTP/1.1\r\nAccept: text/xml, application/xml\r\nUser-Agent: PS2\r\n"; // 0x003A6B28
extern const char kUpnpGetEnd[] = "Connection: Keep-Alive\r\n\r\n"; // 0x003A6B68

extern const char kUpnpAddPost[] = "POST ";              // 0x003A6B84
extern const char kUpnpAddHeader[] = UPNP_POST_HEADER;   // 0x003A6B90
extern const char kUpnpAddAction[] = "#AddPortMapping\"\r\nUser-Agent: PS2\r\n"; // 0x003A6BD4
extern const char kUpnpAddHeaderEnd[] = UPNP_NO_CACHE;   // 0x003A6BF8
extern const char kUpnpAddBody[] = UPNP_ENVELOPE "<m:AddPortMapping xmlns:m=\""; // 0x003A6C30
extern const char kUpnpAddRemoteHost[] = "\"><NewRemoteHost" UPNP_TYPE("string"); // 0x003A6D08
extern const char kUpnpAddExternalPort[] = "</NewRemoteHost><NewExternalPort" UPNP_TYPE("ui2"); // 0x003A6D58
extern const char kUpnpAddInternalPort[] =               // 0x003A6DB8
    "</NewExternalPort><NewProtocol" UPNP_TYPE("string") "UDP</NewProtocol><NewInternalPort" UPNP_TYPE("ui2");
extern const char kUpnpAddClient[] = "</NewInternalPort><NewInternalClient" UPNP_TYPE("string"); // 0x003A6E78
extern const char kUpnpAddEnd[] =                        // 0x003A6EE0
    "</NewInternalClient><NewEnabled" UPNP_TYPE("boolean") "1</NewEnabled><NewPortMappingDescription" UPNP_TYPE("string")
    "Criterion Games port mapping</NewPortMappingDescription><NewLeaseDuration" UPNP_TYPE("ui4")
    "0</NewLeaseDuration></m:AddPortMapping></SOAP-ENV:Body></SOAP-ENV:Envelope>\r\n\r\n";

extern const char kUpnpFindPost[] = "POST ";             // 0x003A707C
extern const char kUpnpFindHeader[] = UPNP_POST_HEADER;  // 0x003A7088
extern const char kUpnpFindAction[] = "#GetSpecificPortMappingEntry\"\r\nUser-Agent: PS2\r\n"; // 0x003A70CC
extern const char kUpnpFindHeaderEnd[] = UPNP_NO_CACHE;  // 0x003A7100
extern const char kUpnpFindBody[] = UPNP_ENVELOPE "<m:GetSpecificPortMappingEntry xmlns:m=\""; // 0x003A7138
extern const char kUpnpFindRemoteHost[] = "\"><NewRemoteHost" UPNP_TYPE("string"); // 0x003A7218
extern const char kUpnpFindExternalPort[] = "</NewRemoteHost><NewExternalPort" UPNP_TYPE("ui2"); // 0x003A7268
extern const char kUpnpFindEnd[] =                       // 0x003A72C8
    "</NewExternalPort><NewProtocol" UPNP_TYPE("string") "UDP</NewProtocol></m:GetSpecificPortMappingEntry></SOAP-ENV:Body></SOAP-ENV:Envelope>\r\n\r\n";

extern const char kUpnpDeletePost[] = "POST ";           // 0x003A7380
extern const char kUpnpDeleteHeader[] = UPNP_POST_HEADER; // 0x003A7388
extern const char kUpnpDeleteAction[] = "#DeletePortMapping\"\r\nUser-Agent: PS2\r\n"; // 0x003A73CC
extern const char kUpnpDeleteHeaderEnd[] = UPNP_NO_CACHE; // 0x003A73F4
extern const char kUpnpDeleteBody[] = UPNP_ENVELOPE "<m:DeletePortMapping xmlns:m=\""; // 0x003A7428
extern const char kUpnpDeleteRemoteHost[] = "\"><NewRemoteHost" UPNP_TYPE("string"); // 0x003A7500
extern const char kUpnpDeleteExternalPort[] = "</NewRemoteHost><NewExternalPort" UPNP_TYPE("ui2"); // 0x003A7550
extern const char kUpnpDeleteEnd[] =                     // 0x003A75B0
    "</NewExternalPort><NewProtocol" UPNP_TYPE("string") "UDP</NewProtocol></m:DeletePortMapping></SOAP-ENV:Body></SOAP-ENV:Envelope>\r\n\r\n";

extern const char kUpnpAddressPost[] = "POST ";          // 0x003A7660
extern const char kUpnpAddressHeader[] = UPNP_POST_HEADER; // 0x003A7668
extern const char kUpnpAddressAction[] = "#GetExternalIPAddress\"\r\nUser-Agent: PS2\r\n"; // 0x003A76AC
extern const char kUpnpAddressHeaderEnd[] = UPNP_NO_CACHE; // 0x003A76D8
extern const char kUpnpAddressBody[] = UPNP_ENVELOPE "<m:GetExternalIPAddress xmlns:m=\""; // 0x003A7710
extern const char kUpnpAddressEnd[] = "\"/></SOAP-ENV:Body></SOAP-ENV:Envelope>\r\n\r\n"; // 0x003A77EC

extern const char kUpnpDevice[] = "urn:schemas-upnp-org:device:wanconnectiondevice"; // 0x003A7818
extern const char kUpnpDescriptionEnd[] = "</root>";     // 0x003A7848

enum
{
    SECONDS_PER_MINUTE = 60,
    SECONDS_PER_HOUR   = 60 * SECONDS_PER_MINUTE,
    SECONDS_PER_DAY    = 24 * SECONDS_PER_HOUR,
    SECONDS_PER_MONTH  = 31 * SECONDS_PER_DAY,      // a coarse calendar: 31-day months
    SECONDS_PER_YEAR   = 12 * SECONDS_PER_MONTH,
};

// FUNCTION: 0x001b5bc0
// The date from the time stamp of a profile (SProfileRecord::Stamp, which counts every month as 31 days too, so the date comes back
// right); the statistics of a save slot show it. `x = y - q * K` and
// `x -= q * K` must stay as they are: they compile differently.
void CDateTime::FromSeconds(unsigned seconds)
{
    { const void *secondsAddr = &seconds; (void)secondsAddr; }   // keeps seconds on the stack, as in the game
    unsigned short years = (unsigned short)(seconds / SECONDS_PER_YEAR);
    unsigned rem = seconds - years * SECONDS_PER_YEAR;
    m_year = years + 2000;
    m_month = (unsigned short)(rem / SECONDS_PER_MONTH);
    rem -= m_month * SECONDS_PER_MONTH;
    m_day = (unsigned short)(rem / SECONDS_PER_DAY);
    rem -= m_day * SECONDS_PER_DAY;
    m_hour = (unsigned short)(rem / SECONDS_PER_HOUR);
    rem -= m_hour * SECONDS_PER_HOUR;
    m_minute = (unsigned short)(rem / SECONDS_PER_MINUTE);
    m_second = (unsigned short)(rem - (rem / SECONDS_PER_MINUTE) * SECONDS_PER_MINUTE);
    m_day++;
    m_month++;
}

// FUNCTION: 0x001b5c60
// The console's language as a LANGUAGE_ number (frontend/flow.h); 1 is English as spoken in North America, 0 English elsewhere and
// any other language.
int GetGameLanguage()
{
    switch (XGetLanguage()) {
    case XC_LANGUAGE_ENGLISH:
        return XGetGameRegion() == XC_GAME_REGION_NA;
    case XC_LANGUAGE_JAPANESE:   return 2;
    case XC_LANGUAGE_GERMAN:     return 3;
    case XC_LANGUAGE_FRENCH:     return 4;
    case XC_LANGUAGE_SPANISH:    return 5;
    case XC_LANGUAGE_ITALIAN:    return 6;
    case XC_LANGUAGE_KOREAN:     return 7;
    case XC_LANGUAGE_TCHINESE:   return 8;
    case XC_LANGUAGE_PORTUGUESE: return 9;
    }
    return 0;
}

// FUNCTION: 0x001b5ce0
// From UTC, which the stamp is in, to the time zone of the console.
void CDateTime::ToLocalTime()
{
    SYSTEMTIME st;
    FILETIME utc, local;
    st.wYear = m_year;
    st.wMonth = m_month;
    st.wDayOfWeek = 0;
    st.wDay = m_day;
    st.wHour = m_hour;
    st.wMinute = m_minute;
    st.wSecond = m_second;
    st.wMilliseconds = 0;
    SystemTimeToFileTime(&st, &utc);
    FileTimeToLocalFileTime(&utc, &local);
    FileTimeToSystemTime(&local, &st);
    m_year = st.wYear;
    m_month = st.wMonth;
    m_day = st.wDay;
    m_hour = st.wHour;
    m_minute = st.wMinute;
    m_second = st.wSecond;
}
