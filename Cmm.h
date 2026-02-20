#ifndef _CMM_H__
#define _CMM_H__

#include <iostream>
#include <sql.h>  // needs to be in front
#include <sqlext.h>
#include <sqltypes.h>
#include <iomanip>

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
    inline bool stringToBool(const std::string& str)   // string * can be none, make it less safer, const means one should not change the string
    {  
        std::string lowerStr = str;
        std::transform(lowerStr.begin(), lowerStr.end(), lowerStr.begin(), ::tolower);
        if (lowerStr == "true" || lowerStr == "1") 
            return true;
        else
            return false;
    };
    inline std::string boolToString(bool bS)   
    {  
        if(bS == true)
            return "TRUE";
        else
            return "FALSE";      
    };
    inline time_t stringToTimeT(const std::string& timestamp)
    {
        std::tm tm{};                 // zero-initialize
        tm.tm_isdst = -1;             // let mktime() decide DST

        std::istringstream ss(timestamp);
        if (timestamp.size() == 8)    // "HH:MM:SS"
        {
            // Fill in today's date (local)
            std::time_t now = std::time(nullptr);
            std::tm localNow{};
            #ifdef _WIN32
                localtime_s(&localNow, &now);
            #else
                localtime_r(&now, &localNow);
            #endif
            tm.tm_year = localNow.tm_year;
            tm.tm_mon  = localNow.tm_mon;
            tm.tm_mday = localNow.tm_mday;

            ss >> std::get_time(&tm, "%H:%M:%S");
        }
        else
        {
            ss >> std::get_time(&tm, "%Y-%m-%d %H:%M:%S");
        }

        if (ss.fail())
        {
            std::cout << "stringToTimeT: Failed to parse timestamp: " << timestamp << std::endl;
            return (time_t)-1; // or throw, if you prefer
        }

        // mktime interprets tm as LOCAL time and applies DST based on tm_isdst
        return std::mktime(&tm);
    }  
    inline std::string timeToString(time_t t)
    {
        std::tm tmStruct{};

    #ifdef _WIN32
        localtime_s(&tmStruct, &t);
    #else
        localtime_r(&t, &tmStruct);
    #endif

        char buffer[20];  // "YYYY-MM-DD HH:MM:SS" = 19 chars + null
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &tmStruct);

        return std::string(buffer);
    }
    inline std::string timeToDayString(time_t t)
    {
        std::tm tmStruct{};

    #ifdef _WIN32
        localtime_s(&tmStruct, &t);
    #else
        localtime_r(&t, &tmStruct);
    #endif

        char buffer[11];  // "YYYY-MM-DD" = 10 chars + null
        std::strftime(buffer, sizeof(buffer), "%Y-%m-%d", &tmStruct);

        return std::string(buffer);
    }
    inline std::string timeToHHMMSS(time_t t)
    {
        std::tm tmStruct{};

    #ifdef _WIN32
        localtime_s(&tmStruct, &t);
    #else
        localtime_r(&t, &tmStruct);
    #endif

        std::ostringstream oss;
        oss << std::put_time(&tmStruct, "%H:%M:%S");
        return oss.str();
    }
    inline std::string getStratSerialCode() 
    {
        // Get the current time
        auto now = std::chrono::system_clock::now();
        
        // Convert to time_t to get calendar time
        time_t currentTime = std::chrono::system_clock::to_time_t(now);
        
        // Convert to milliseconds
        auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()) % 1000;
        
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
   inline std::string creatCurrentTimeStamp()
    {
        auto now = std::chrono::system_clock::now();
        auto duration = now.time_since_epoch();
        auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(duration) % 1000;

        time_t tt = std::chrono::system_clock::to_time_t(now);

        std::tm tmStruct{};
    #ifdef _WIN32
        localtime_s(&tmStruct, &tt);
    #else
        localtime_r(&tt, &tmStruct);
    #endif

        std::ostringstream oss;
        oss << std::put_time(&tmStruct, "%Y.%m.%d_%H.%M.%S")
            << '_' << std::setfill('0') << std::setw(3) << milliseconds.count();

        return oss.str();
    }
    inline time_t GetTodaySettlementTime(time_t cSettleTime)
    {
        // 1) Extract hour/min/sec from cSettleTime (local time)
        std::tm settleTm{};
    #ifdef _WIN32
        localtime_s(&settleTm, &cSettleTime);
    #else
        localtime_r(&cSettleTime, &settleTm);
    #endif
        int hour = settleTm.tm_hour;
        int minute = settleTm.tm_min;
        int second = settleTm.tm_sec;

        // 2) Get today's date (local time)
        time_t now = time(nullptr);
        std::tm todayTm{};
    #ifdef _WIN32
        localtime_s(&todayTm, &now);
    #else
        localtime_r(&now, &todayTm);
    #endif

        // 3) Combine today's date + settlement time
        todayTm.tm_hour = hour;
        todayTm.tm_min  = minute;
        todayTm.tm_sec  = second;
        todayTm.tm_isdst = -1; // let mktime determine DST

        time_t settlementToday = mktime(&todayTm);

        // 4) If already passed, use tomorrow
        if (settlementToday > now)
            return settlementToday;

        // add one day and normalize again (DST-safe)
        todayTm.tm_mday += 1;
        todayTm.tm_isdst = -1;
        return mktime(&todayTm);
    }
    inline  std::string arrayToString(int arr[], int iSize)
    {
        std::string result;
        for (size_t i = 0; i < iSize; ++i) 
        {
            result += std::to_string(arr[i]);
            if (i < iSize - 1) 
                result += "|"; // Add delimiter
        }
        return result;
    }
    inline std::string arrayToString(double arr[], int iSize)
    {
        std::string result;
        for (size_t i = 0; i < iSize; ++i) 
        {
            result += doubleToString(arr[i]);
            if (i < iSize - 1) 
                result += "|"; // Add delimiter
        }
        return result;
    }
    inline std::string arrayToString(std::string arr[], int iSize)
    {
        std::string result;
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
        std::tm tmStruct{};

    #ifdef _WIN32
        localtime_s(&tmStruct, &timestamp);
    #else
        localtime_r(&timestamp, &tmStruct);
    #endif

        return static_cast<DayOfWeek>(tmStruct.tm_wday);
    }
    inline bool containsSubstring(const std::string& str, const std::string& substr) 
    { return str.find(substr) != std::string::npos;}
    inline std::string replaceSubstring(std::string str, const std::string& toReplace, const std::string& replaceWith) 
    {
        size_t pos = str.find(toReplace);
        while (pos != std::string::npos) {
            str.replace(pos, toReplace.length(), replaceWith);
            pos = str.find(toReplace, pos + replaceWith.length());
        }
        return str;
    }
    inline std::string roundToAndConvertToString(double number) // keep up to 10 valid number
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
    inline  std::vector<std::string> splitString(const std::string& str, const std::string& delimiter) 
    {
        std::vector<std::string> tokens;
        size_t start = 0;
        size_t end = str.find(delimiter);

        while (end != std::string::npos) {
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
        timeInfo.tm_isdst = -1;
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
    inline  std::string roundToDigitString(double value, int k) 
    {
        // Round to the 10th digit after the decimal
        long iBase = pow(10, k); 
        double roundedValue = std::round(value * iBase) / iBase;
        // Convert to string with fixed precision
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(k) << roundedValue;
        return oss.str();
    }
    inline std::string doubleToString(double value)
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(8) << value;  // Use a high precision to capture the full value
        std::string str = oss.str();
        str.erase(str.find_last_not_of('0') + 1, std::string::npos);

         // If there’s a trailing dot after removing zeros, remove it as well
        if (str.back() == '.') 
            str.pop_back();   

        return str;
    }  

    inline std::string GetHostName() 
    { 
        char hostname[1024];  // Buffer to store the hostname
        memset(hostname, 0, sizeof(hostname));  // Clear the buffer
    
        // Get the hostname
        if (gethostname(hostname, sizeof(hostname)) == 0) {
            return std::string(hostname);  // Convert C-string to std::string and return
        } else {
            throw std::runtime_error("Error getting hostname");  // Handle error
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
            std::cerr << "Error: Failed to bind socket to port " << port << std::endl;
            close(sockfd);  // Close the socket if bind fails
            return -1;
        }       

        std::cout << "UDP socket created and binded to port " << port << std::endl;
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
            std::cerr << "Error: Failed to receive data" << std::endl;
            return -1;  // Return -1 to indicate an error
        }

        return static_cast<int>(receivedBytes);  // Return the number of bytes received
    }

    // Function to send a packet
    inline bool sendUDPPacket(int udpSocket, const std::string& ipAddress, unsigned short port, const std::string& message) 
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
            std::cerr << "sendUDPPacket Error: Failed to send message" << "ipAddress"<<ipAddress<<":"<<port<<","<<udpSocket<<","<<message<< std::endl;
            return false;  // Return false if sending fails
        }

        //std::cout << "Sent " << sentBytes << " bytes to " << ipAddress << ":" << port << std::endl;
        return true;  // Return true if sending is successful
       
    }

    inline void closeUdpSocket(int sock) 
    {
        if (sock >= 0) {
            close(sock);  // Close the socket using close() in Linux
            std::cout << "Socket closed successfully." << std::endl;
        } else {
            std::cerr << "Invalid socket descriptor." << std::endl;
        }
    }
    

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
    

    inline std::string trim(const std::string& str) 
    {
        size_t first = str.find_first_not_of(" \n\r\t");
        size_t last = str.find_last_not_of(" \n\r\t");
        return (first == std::string::npos) ? "" : str.substr(first, (last - first + 1));
    } 
};


#endif