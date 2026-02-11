#ifndef _CMM_H__
#define _CMM_H__

#include <iostream>
#include <sql.h>  // needs to be in front
#include <sqlext.h>
#include <sqltypes.h>

#include <cstring>   // For memset()
#include <unistd.h>
#include <sys/types.h>
#include <ifaddrs.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <ctime>
#include <mutex>
#include <sstream>
#include <vector>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <condition_variable>
#include <map>
#include <unordered_map>
#include <thread>


using namespace std; 

enum class DayOfWeek { SUNDAY, MONDAY, TUESDAY, WEDNESDAY,  THURSDAY,  FRIDAY,  SATURDAY};

class CMM
{
 public:
    inline int Sign(int x)
    {
        if (x > 0)
             return 1;
        if (x < 0) 
            return -1;
        return 0;
    }    
    inline bool stringToBool(const string& str)   // string * can be none, make it less safer, const means one should not change the string
    {  
        string lowerStr = str;
        transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), ::tolower);
        if (lowerStr == "true" || lowerStr == "1") 
            return true;
        else
            return false;
    };
    inline string boolToString(bool bS)   
    {  
        if(bS == true)
            return "TRUE";
        else
            return "FALSE";      
    };
    inline time_t stringToTimeT(const string& timestamp)   // time_t is indepentant of local time-zone
    {
        tm tm = {};
        tm.tm_isdst = 1; //Explicitly set tm_isdst to 1 to take day time saving effect
        istringstream ss(timestamp);
       
        if (timestamp.length() == 8)// "HH:MM:SS" format
        {  
            // Get the current date
            time_t now = time(nullptr);
            struct tm * currentTime = localtime(&now);
            tm.tm_year = currentTime->tm_year;
            tm.tm_mon = currentTime->tm_mon;
            tm.tm_mday = currentTime->tm_mday;
            ss >> get_time(&tm, "%H:%M:%S");
        }
        else
        {
            ss >> get_time(&tm, "%Y-%m-%d %H:%M:%S");//Parse the timestamp. Here, we assume the format is "YYYY-MM-DD HH:MM:SS".    
            if (ss.fail()) cout<<"stringToTimeT: Failed to parse timestamp"<<timestamp<<endl;
        }
        return mktime(&tm); // Convert to time_t
    }   
    inline string timeToString(time_t time) 
    {
        struct tm * timeInfo;
        timeInfo = localtime(&time);   
        char buffer[20];  // Buffer should be large enough for "yyyy-mm-dd HH:MM:SS\0"
        // Format the time into the buffer
        strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeInfo);
        // Return the formatted string
        return std::string(buffer);
    }    
    inline string timeToDayString(time_t time) 
    {
        struct tm * timeInfo;
        timeInfo = localtime(&time);   
        char buffer[20];  // Buffer should be large enough for "yyyy-mm-dd HH:MM:SS\0"
        // Format the time into the buffer
        strftime(buffer, sizeof(buffer), "%Y-%m-%d", timeInfo);
        // Return the formatted string
        return std::string(buffer);
    } 
    inline string timeToHHMMSS(time_t timeValue) 
    {
        // Convert time_t to tm structure for local time
        struct tm *localTime = localtime(&timeValue);

        // Create a string stream to format the time
        std::ostringstream oss;
        oss << put_time(localTime, "%H:%M:%S");

        // Return the formatted string
        return oss.str();
    }  
    inline string getStratSerialCode() 
    {
        // Get the current time
        auto now = chrono::system_clock::now();
        
        // Convert to time_t to get calendar time
        time_t currentTime = chrono::system_clock::to_time_t(now);
        
        // Convert to milliseconds
        auto milliseconds = chrono::duration_cast<chrono::milliseconds>(now.time_since_epoch()) % 1000;
        
        // Create a tm struct for the local time
        tm localTime;
        #ifdef _WIN32
            localtime_s(&localTime, &currentTime);
        #else
            localtime_r(&currentTime, &localTime);
        #endif
        
        // Format the time into the desired format
        std::stringstream ss;
        ss << std::put_time(&localTime, "%m%d%H%M%S") << std::setw(3) << std::setfill('0') << milliseconds.count()<<GetHostName();
        
        return ss.str();
    }
    inline string creatCurrentTimeStamp()
    {
        auto now = chrono::system_clock::now();  // Convert to time_t to use with std::put_time
        auto duration = now.time_since_epoch();   // Get the duration since epoch in milliseconds
        auto milliseconds = chrono::duration_cast<chrono::milliseconds>(duration) % 1000;
        auto time_point = chrono::system_clock::to_time_t(now); // Convert to time_t to use with std::put_time
        tm time_info = *localtime(&time_point);  // Convert to tm struct
        ostringstream oss;
        oss << put_time(&time_info, "%Y.%m.%d_%H.%M.%S") << '_' << setfill('0') << setw(3) << milliseconds.count(); // Format the time including milliseconds
        return oss.str();

    }
    inline time_t GetTodaySettlementTime(time_t cSettleTime)
    {        
        struct tm* originalTm = localtime(&cSettleTime);
        int hour = originalTm->tm_hour;
        int minute = originalTm->tm_min;
        int second = originalTm->tm_sec;

        // Get current time and adjust it to today's date
        time_t now = time(nullptr);
        struct tm* todayTm = localtime(&now);

        // Set today's date with the original time's hour, minute, and second
        todayTm->tm_hour = hour;
        todayTm->tm_min = minute;
        todayTm->tm_sec = second;

        // Convert back to time_t
        time_t oldSettlementTime = mktime(todayTm);

        time_t cCurTime = time(0);
        if (oldSettlementTime > cCurTime)
            return oldSettlementTime;
        else
            return oldSettlementTime+86400;
    }
    inline string arrayToString(int arr[], int iSize)
    {
        string result;
        for (size_t i = 0; i < iSize; ++i) 
        {
            result += std::to_string(arr[i]);
            if (i < iSize - 1) 
                result += "|"; // Add delimiter
        }
        return result;
    }
    inline string arrayToString(double arr[], int iSize)
    {
        string result;
        for (size_t i = 0; i < iSize; ++i) 
        {
            result += doubleToString(arr[i]);
            if (i < iSize - 1) 
                result += "|"; // Add delimiter
        }
        return result;
    }
    inline string arrayToString(string arr[], int iSize)
    {
        string result;
        for (size_t i = 0; i < iSize; ++i) 
        {
            result += arr[i];
            if (i < iSize - 1) 
                result += "|"; // Add delimiter
        }
        return result;
    }
    inline DayOfWeek getDayOfWeek(time_t timestamp) 
    {
        struct tm *timeInfo;
        timeInfo = localtime(&timestamp);
        return static_cast<DayOfWeek>(timeInfo->tm_wday);
    }
    inline bool containsSubstring(const string& str, const string& substr) 
    { return str.find(substr) != string::npos;}
    inline string replaceSubstring(string str, const std::string& toReplace, const std::string& replaceWith) 
    {
        size_t pos = str.find(toReplace);
        while (pos != std::string::npos) {
            str.replace(pos, toReplace.length(), replaceWith);
            pos = str.find(toReplace, pos + replaceWith.length());
        }
        return str;
    }
    inline string roundToAndConvertToString(double number) // keep up to 10 valid number
    {
        // Round the number to the nearest fifth decimal place
        double roundedNumber = std::round(number * 10000000000.0) / 10000000000.0;
    
        // Convert the rounded number to a string with fixed-point notation and precision
        std::ostringstream out;
        out << std::fixed << std::setprecision(5) << roundedNumber;
        std::string str = out.str();

        // Remove trailing zeros
        str.erase(str.find_last_not_of('0') + 1, std::string::npos);
        if (str.back() == '.') {
            str.pop_back();  // Remove the trailing decimal point if it's the last character
        }
        return str;
    }
    inline vector<string> splitString(const string& str, const string& delimiter) 
    {
        vector<string> tokens;
        size_t start = 0;
        size_t end = str.find(delimiter);

        while (end != string::npos) {
            tokens.push_back(str.substr(start, end - start));
            start = end + delimiter.length();
            end = str.find(delimiter, start);
        }

        // Add the last token
        tokens.push_back(str.substr(start));
        return tokens;
    }
    inline time_t SQLTimestampToTimeT(const SQL_TIMESTAMP_STRUCT& sqlTimestamp) 
    {
        struct tm timeInfo = {};
        timeInfo.tm_year = sqlTimestamp.year - 1900;  // tm_year is years since 1900
        timeInfo.tm_mon = sqlTimestamp.month - 1;     // tm_mon is 0-based (0 = January)
        timeInfo.tm_mday = sqlTimestamp.day;
        timeInfo.tm_hour = sqlTimestamp.hour;
        timeInfo.tm_min = sqlTimestamp.minute;
        timeInfo.tm_sec = sqlTimestamp.second;
    
        // Convert struct tm to time_t
        time_t timeValue = mktime(&timeInfo);
        return timeValue;
    }
    inline string roundToDigitString(double value, int k) 
    {
        // Round to the 10th digit after the decimal
        long iBase = pow(10, k); 
        double roundedValue = std::round(value * iBase) / iBase;
        // Convert to string with fixed precision
        ostringstream oss;
        oss << fixed << setprecision(k) << roundedValue;
        return oss.str();
    }
    inline string doubleToString(double value)
    {
        ostringstream oss;
        oss << std::fixed << std::setprecision(8) << value;  // Use a high precision to capture the full value
        string str = oss.str();
        str.erase(str.find_last_not_of('0') + 1, std::string::npos);

         // If there’s a trailing dot after removing zeros, remove it as well
        if (str.back() == '.') 
            str.pop_back();   

        return str;
    }  

    inline string GetHostName() 
    { 
        char hostname[1024];  // Buffer to store the hostname
        memset(hostname, 0, sizeof(hostname));  // Clear the buffer
    
        // Get the hostname
        if (gethostname(hostname, sizeof(hostname)) == 0) {
            return string(hostname);  // Convert C-string to std::string and return
        } else {
            throw runtime_error("Error getting hostname");  // Handle error
        }
       
    }

    inline int openUdpSocket(int port) 
    {
            // Create a UDP socket
        int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0) {
            std::cerr << "Error: Failed to create socket" << std::endl;
            return -1;
        }

        // Define the address structure
        struct sockaddr_in addr;
        memset(&addr, 0, sizeof(addr));  // Zero out the address structure
        addr.sin_family = AF_INET;       // IPv4
        addr.sin_addr.s_addr = INADDR_ANY; // Accept any incoming connection
        addr.sin_port = htons(port);     // Port (convert to network byte order)

        // Bind the socket to the port
        if (bind(sockfd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
            cerr << "Error: Failed to bind socket to port " << port << endl;
            close(sockfd);  // Close the socket if bind fails
            return -1;
        }       

        cout << "UDP socket created and binded to port " << port << endl;
        return sockfd;  // Return the socket file descriptor
    }

    inline int openUdpSocket() 
    {
        // Create a UDP socket
        int sockfd = socket(AF_INET, SOCK_DGRAM, 0);
        if (sockfd < 0) {
            std::cerr << "Error: Failed to create socket" << std::endl;
            return -1;
        }

        std::cout << "UDP socket created successfully sockfd=" <<sockfd<<std::endl;
        return sockfd;  // Return the socket file descriptor
    }

    inline int receiveUdpData(int recvSocket, char* recvBuf, int recvBufLen) // Function to receive data from the UDP socket
    {
       // Define the sender address structure
        struct sockaddr_in senderAddr;
        socklen_t addrLen = sizeof(senderAddr);

        // Receive data from the socket
        ssize_t receivedBytes = recvfrom(recvSocket, recvBuf, recvBufLen, 0, (struct sockaddr*)&senderAddr, &addrLen);
        
        // Check for errors
        if (receivedBytes < 0) {
            cerr << "Error: Failed to receive data" << endl;
            return -1;  // Return -1 to indicate an error
        }

        return static_cast<int>(receivedBytes);  // Return the number of bytes received
    }

    // Function to send a packet
    inline bool sendUDPPacket(int udpSocket, const string& ipAddress, unsigned short port, const string& message) 
    {
        struct sockaddr_in destAddr;
        memset(&destAddr, 0, sizeof(destAddr));  // Clear the address structure
        destAddr.sin_family = AF_INET;           // IPv4
        destAddr.sin_port = htons(port);         // Port (convert to network byte order)

        // Convert IP address from text to binary form
        if (inet_pton(AF_INET, ipAddress.c_str(), &destAddr.sin_addr) <= 0) {
            std::cerr << "sendUDPPacket Error: Invalid IP address" << std::endl;
            return false;  // Return false if the IP address is invalid
        }

        // Send the message
        ssize_t sentBytes = sendto(udpSocket, message.c_str(), message.length(), 0,
                                    (struct sockaddr*)&destAddr, sizeof(destAddr));
        
        // Check for errors in sending
        if (sentBytes < 0) {
            std::cerr << "sendUDPPacket Error: Failed to send message" << "ipAddress"<<ipAddress<<":"<<port<<","<<udpSocket<<","<<message<<endl;
            return false;  // Return false if sending fails
        }

        //std::cout << "Sent " << sentBytes << " bytes to " << ipAddress << ":" << port << std::endl;
        return true;  // Return true if sending is successful
       
    }

    inline void closeUdpSocket(int sock) 
    {
        if (sock >= 0) {
            close(sock);  // Close the socket using close() in Linux
            cout << "Socket closed successfully." << endl;
        } else {
            cerr << "Invalid socket descriptor." << endl;
        }
    }

    /*inline string GetHostIpAddr()
    {   
        char hostname[256];  // Buffer to hold the hostname
        if (gethostname(hostname, sizeof(hostname)) != 0) {
            std::cerr << "Error: Unable to get hostname" << std::endl;
            return "";  // Return an empty string on error
        }

        struct addrinfo hints, *res;
        memset(&hints, 0, sizeof(hints));  // Clear hints structure
        hints.ai_family = AF_INET;         // IPv4
        hints.ai_socktype = SOCK_STREAM;    // TCP (not used but required)

        // Get address info
        if (getaddrinfo(hostname, nullptr, &hints, &res) != 0) {
            std::cerr << "Error: Unable to get IP address" << std::endl;
            return "";  // Return an empty string on error
        }

        // Convert the first address to a string
        char ip[INET_ADDRSTRLEN];  // Buffer for the IP address string
        struct sockaddr_in* sockaddr = reinterpret_cast<struct sockaddr_in*>(res->ai_addr);
        inet_ntop(AF_INET, &(sockaddr->sin_addr), ip, sizeof(ip));

        freeaddrinfo(res);  // Free the address info
        return std::string(ip);  // Return the IP address as a string
    }*/

   inline std::string GetHostIpAddr() 
   {
        struct ifaddrs *interfaces = nullptr;
        struct ifaddrs *temp_addr = nullptr;
        std::string ipAddress = "";

        // Get the list of network interfaces
        if (getifaddrs(&interfaces) == 0) {
            // Loop through all the interfaces
            for (temp_addr = interfaces; temp_addr != nullptr; temp_addr = temp_addr->ifa_next) {
                // Check if the address family is AF_INET (IPv4)
                if (temp_addr->ifa_addr->sa_family == AF_INET) {
                    // Check that the interface is not the loopback interface
                    if (strcmp(temp_addr->ifa_name, "lo") != 0) {
                        // Get the IP address
                        char addressBuffer[INET_ADDRSTRLEN];
                        void* addr_ptr = &((struct sockaddr_in*)temp_addr->ifa_addr)->sin_addr;
                        inet_ntop(AF_INET, addr_ptr, addressBuffer, sizeof(addressBuffer));
                        ipAddress = addressBuffer;  // Store the first valid IP address found
                        break;  // Exit loop after finding a valid IP address
                    }
                }
            }
        }
        
        // Free the list of network interfaces
        freeifaddrs(interfaces);

        return ipAddress;
    }
    

    string trim(const string& str) 
    {
        size_t first = str.find_first_not_of(" \n\r\t");
        size_t last = str.find_last_not_of(" \n\r\t");
        return (first == string::npos) ? "" : str.substr(first, (last - first + 1));
    } 
};


#endif