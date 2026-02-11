## in windows, one can run mingw32-make to run make file
## -c means only compile to -o, -g compiling that can be read by debugger like gdb
## all: This is the default target that will build the project.

CFLAGS = -I/opt/microsoft/msodbcsql18/include -I/usr/include
LDFLAGS = -L/opt/microsoft/msodbcsql18/lib64 -lodbc

CC = g++
SRCS = SpreadAlgo.cpp Debug.cpp DBSQLHandler.cpp OrderHandler.cpp \
	OrderHandler_API.cpp OrderHandler_Calculation.cpp OrderHandler_Check.cpp \
	OrderHandler_Communication.cpp OrderHandler_Misc.cpp \
	OrderHandler_PublicInterface.cpp OrderHandler_RiskManagement.cpp \
	APIHandler.cpp BGServiceHandler.cpp LTrader.cpp ZTrader.cpp Main.cpp

OBJS = $(SRCS:.cpp=.o)
TARGET = ZTraderCPP



# compile source code into obj files
 %.o: %.cpp
	$(CC) -g -c $< -o $@  $(CFLAGS) 

#link obj file into executable
all: $(OBJS)
	$(CC) -o $(TARGET) $(OBJS) $(LDFLAGS)

# clean files, for 
	rm -f $(OBJS)



