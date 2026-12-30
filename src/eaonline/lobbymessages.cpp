// EA online SDK: the messages of the lobby. It must be a file of its own: its table and its strings, .rdata 0x36F228-0x36F7E1, stand between those
// of xlusermessages.cpp and xluserxbox.cpp. The texts stand in the order of the server's error codes in g_aLobbyErr (lobbyapi.cpp).
#include "eaonline/onlinemessage.h"

extern "C" {

// DATA: 0x0036F228 _LobbySessionMessages
const OnlineMessageT LobbySessionMessages[14] =
{
    { 1, "Unknown Error", "An unknown error occurred.", "Please retry again later." },
    { 1, "Error", "A database error has occured.", "Please try again later." },
    { 1, "Invalid Gamertag", "The Gamertag you selected is not appropriate.", "Please enter a different Gamertag and try again." },
    { 1, "Invalid Gamertag", "The Gamertag you selected is invalid.", "Please enter a valid Gamertag and try again." },
    { 1, "Error", "Missing parameter(s).", "" },
    { 1, "Error", "Someone is already logged in with this Gamertag.", "Please try again later." },
    { 1, "Locked Account", "Your account has been locked by Electronic Arts.", "Please contact EA customer support." },
    { 1, "Reserved", "The Gamertag you selected is reserved.", "Please enter another Gamertag and try again." },
    { 1, "Server Error", "You are unable to connect to the EA server at this time.", "Please check your network connection or try again later." },
    { 1, "Error", "The EA server is currently down.", "" },
    { 1, "Error", "Your connection has been interrupted.",
      "Please check to see if you are still connected to your ISP or try again later." },
    { 1, "Invalid Device", "A cheat device has been detected on your system.",
      "You will now be disconnected from the EA server. Remove the device if you want to reconnect." },
    { 1, "Information", "Your password will be sent to the email address associated with this account.", "" },
    { 1, "Information", "Your account information will be emailed to you shortly.", "" },
};

}
