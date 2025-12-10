/*
 * FTP Serveur for ESP8266
 * based on FTP Serveur for Arduino Due and Ethernet shield (W5100) or WIZ820io (W5200)
 * based on Jean-Michel Gallego's work
 * modified to work with esp8266 SPIFFS by David Paiva david@nailbuster.com
 * 
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */
//  2017: modified by @robo8080
//  2019: modified by @HenrikSte
//  2021: modified by FKSN
//  2022: modified by FKSN adding espressif 5.1.0 SD card support


// Includes
#include "ESP32FtpServer.hpp"
#include <WiFiServer.h>

// Module globals
WiFiServer ftpServer( FTP_CTRL_PORT );
WiFiServer dataServer( FTP_DATA_PORT_PASV );
const char FTP_Months[][4]={"Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec"};			// Monate als String

HalTWatch *FTP_T_Watch = HalTWatch::getInstance();                             // Global Class for the HAL of the watch

// Methods
void FtpServer::begin(String uname, String pword)
{
  // Tells the ftp server to begin listening for incoming connection
	_FTP_USER=uname;
	_FTP_PASS = pword;

  uint8_t cardType = FTP_T_Watch->sdCard.fatType();

  if(cardType != 32)
  {
      FTP_DEBUG_LOG("FTP: No SD card with Fat32 attached");
      return;
  }

	ftpServer.begin();
	delay(10);
	dataServer.begin();	
	delay(10);
	millisTimeOut = (uint32_t)FTP_TIME_OUT * 60 * 1000;
	millisDelay = 0;
	cmdStatus = 0;

  iniVariables();
}

void FtpServer::stop(void)
{
  ftpServer.stop();
  dataServer.stop();
}

void FtpServer::iniVariables()
{
  // Default for data port
  dataPort = FTP_DATA_PORT_PASV;
  
  // Set the root directory
  strcpy( cwdName, "/" );

  rnfrCmd = false;
  transferStatus = 0;
}

int FtpServer::handleFTP()
{
  if((int32_t) ( millisDelay - millis() ) > 0 )
    return 0;

  if (ftpServer.hasClient()) {
	  client.stop();
	  client = ftpServer.available();
  }
  
  
  if( cmdStatus == 0 )
  {
    if( client.connected())
      disconnectClient();
    cmdStatus = 1;
  }
  else if( cmdStatus == 1 )         // Ftp server waiting for connection
  {
    abortTransfer();
    iniVariables();
	  FTP_DEBUG_LOG("FTP: Ftp server waiting for connection on port %u",FTP_CTRL_PORT);
    cmdStatus = 2;
  }
  else if( cmdStatus == 2 )         // Ftp server idle
  {
   		
    if( client.connected() )                // A client connected
    {
      clientConnected();      
      millisEndConnection = millis() + 10 * 1000 ; // wait client id during 10 s.
      cmdStatus = 3;
    }
  }
  else if( readChar() > 0 )         // got response
  {
    if( cmdStatus == 3 )            // Ftp server waiting for user identity
      if( userIdentity() )
        cmdStatus = 4;
      else
        cmdStatus = 0;
    else if( cmdStatus == 4 )       // Ftp server waiting for user registration
      if( userPassword() )
      {
        cmdStatus = 5;
        millisEndConnection = millis() + millisTimeOut;
      }
      else
        cmdStatus = 0;
    else if( cmdStatus == 5 )       // Ftp server waiting for user command
    {
      if( ! processCommand())
        cmdStatus = 0;
      else
        millisEndConnection = millis() + millisTimeOut;
    }
  }
  else if (!client.connected() || !client)
  {
	  cmdStatus = 1;
	  FTP_DEBUG_LOG("FTP: Client disconnected");
  }

  if( transferStatus == 1 )         // Retrieve data
  {
    if( ! doRetrieve())
      transferStatus = 0;
  }
  else if( transferStatus == 2 )    // Store data
  {
    if( ! doStore())
      transferStatus = 0;
  }
  else if( cmdStatus > 2 && ! ((int32_t) ( millisEndConnection - millis() ) > 0 ))
  {
	  client.print("530 Timeout\r\n");
    millisDelay = millis() + 200;    // delay of 200 ms
    cmdStatus = 0;
  }

  return transferStatus!=0 || cmdStatus !=0;
}

void FtpServer::clientConnected()
{
	FTP_DEBUG_LOG("FTP: Client connected!");

  client.print("220 Welcome to FTP for ESP32\r\n220 By David Paiva\r\n220 modified by Fredward 2021-2022\r\n220 Version " FTP_SERVER_VERSION "\r\n");
  iCL = 0;
}

void FtpServer::disconnectClient()
{
	FTP_DEBUG_LOG("FTP: Disconnecting client");

  abortTransfer();
  client.print("221 Goodbye\r\n");
  client.stop();
}

boolean FtpServer::userIdentity()
{	
  if(command == NULL || parameters == NULL)
  {
    FTP_DEBUG_LOG( "FTP: userIdentity received NULL for command or parameter");
    millisDelay = millis() + 100;  // delay of 100 ms
    return false;
  }

  if( strncmp( command, "USER", sizeof(command)-1))
  {
    client.print("500 Syntax error\r\n");
  }
  if( strncmp( parameters, _FTP_USER.c_str(), sizeof(parameters)-1))
  {
    client.print("530 User not found\r\n");
  }
  else
  {
    client.print("331 OK. Password required\r\n");
    strcpy( cwdName, "/" );
    return true;
  }
  millisDelay = millis() + 100;  // delay of 100 ms
  return false;
}

boolean FtpServer::userPassword()
{
  if( strncmp( command, "PASS", sizeof(command)-1 ))
  { 
    client.print("500 Syntax error\r\n");
  }
  else if( strncmp( parameters, _FTP_PASS.c_str() ,sizeof(parameters)-1))
  {
    client.print("530 Wrong password\r\n");
  }
  else
  {
    FTP_DEBUG_LOG( "FTP: OK. Waiting for commands");
    client.print("230 OK\r\n");
    return true;
  }
  millisDelay = millis() + 100;  // delay of 100 ms
  return false;
}

boolean FtpServer::processCommand()
{
  ///////////////////////////////////////
  //                                   //
  //      ACCESS CONTROL COMMANDS      //
  //                                   //
  ///////////////////////////////////////

  //
  //  CDUP - Change to Parent Directory 
  //
  if( ! strcmp( command, "CDUP" ))
  {
    uint32_t len = strlen(cwdName);
    char *pch=0;

    // if greater than "/"
    if(len>1)
    {
      if(cwdName[len-1]=='/')
      {
        cwdName[len-1]=0;                         // Remove last "/" at the end
      }

      // "/test/folder" to "/test/"
      pch = strrchr((const char*) cwdName,'/');   // Search from last occurence of "/" in string "/test/folder/" and set pointer to
      pch++;
      *pch=0;                                     // remove last everthing after "/"

      uint32_t len_new = strlen(cwdName);         // Get new length
      if(cwdName[len_new-1] == '/')               // Remove / at the end
      {
        cwdName[len_new-1] = 0;
      }
    }
    
    // if string is now somehow empty navigate into root
    if(strlen(cwdName)<=1)
    {
      cwdName[0]='/';
      cwdName[1]=0;
    }

    FTP_DEBUG_LOG("FTP: CDUP to \"%s\" len: %u",cwdName, strlen(cwdName));
    FTP_DEBUG_FLUSH();

	  client.printf("250 Ok. Current directory is \"%s\"\r\n", cwdName);
  }
  //
  //  SYST - Print system information
  //
  else if(!strcmp(command, "SYST"))
  {
    client.print("215 ESP32\r\n");
  }
  //
  //  CWD - Change Working Directory
  //
  else if( ! strcmp( command, "CWD" ))
  {
    if( strcmp( parameters, "." ) == 0 )  // 'CWD .' is the same as PWD command
      client.printf("257 \"%s\" is your current directory\r\n", cwdName);
    else if( strcmp( parameters, ".." ) == 0 )  // 'CWD .' is the same as PWD command
    {
      uint32_t len = strlen(cwdName);
      cwdName[len-1]=0;
      char* pch=0;
      pch = strrchr((const char*) cwdName,'/');
      pch++;
      *pch=0;

      client.printf("257 \"%s\" return to parent folder\r\n", cwdName);
    }
    else 
    {      
      FTP_DEBUG_LOG("FTP: CWD Paras=%s",parameters);
      FTP_DEBUG_LOG("FTP: CWD=%s",cwdName);
      
      String dir;

      if (parameters[0]=='/')
      {
        dir = parameters;
      }
      else if (!strcmp(cwdName,"/")) // avoid "\\newdir"
      {
        dir = String("/") + parameters;
      }
      else
      {
        dir = String(cwdName) +"/" + parameters;
      }   

      // some FTP clients ask for /folder/ with an ending /, remove the ending / because FTP_T_Watch->sdCard.exists will not work with it
      if((dir.lastIndexOf("/") == (dir.length()-1)) && dir.length()>1)
      {
        dir = dir.substring(0,dir.length()-1);
        
        FTP_DEBUG_LOG("FTP: CWD trunc dir: %s",dir.c_str());
      }     

      if (FTP_T_Watch->sdCard.exists(dir))
      {
        strcpy(cwdName, dir.c_str());
        client.printf("250 CWD Ok. Current directory is \"%s\"\r\n",dir.c_str());

        FTP_DEBUG_LOG("FTP: 250 CWD Ok. Current directory is \"%s\"", dir.c_str());
      }
      else
      {
        client.printf("550 directory or file does not exist \"%s\"\r\n", parameters);

        FTP_DEBUG_LOG("FTP: 550 directory or file does not exist \"%s\"", parameters);
      }
    }
  }
  //
  //  PWD - Print Directory
  //
  else if( ! strcmp( command, "PWD" ))
  {
    client.printf("257 \"%s\" is your current directory\r\n", cwdName);
  }
  //
  //  QUIT
  //
  else if( ! strcmp( command, "QUIT" ))
  {
    disconnectClient();
    return false;
  }

  ///////////////////////////////////////
  //                                   //
  //    TRANSFER PARAMETER COMMANDS    //
  //                                   //
  ///////////////////////////////////////

  //
  //  MODE - Transfer Mode 
  //
  else if( ! strcmp( command, "MODE" ))
  {
    if( ! strcmp( parameters, "S" ))
      { client.print("200 S Ok\r\n"); }
    else
      { client.print("504 Only S(tream) is suported\r\n"); }
  }
  //
  //  PASV - Passive Connection management
  //
  else if( ! strcmp( command, "PASV" ))
  {
    if (data.connected()) { data.stop(); }
 
    // If network not connected, use AP IP instead
    dataIp = WiFi.isConnected() ? WiFi.localIP() : IPAddress(0,0,0,0);
  	dataPort = FTP_DATA_PORT_PASV;

    FTP_DEBUG_LOG("FTP: Connection management set to passive");
    FTP_DEBUG_LOG("FTP: Data port set to %u", dataPort);
    
    client.printf( "227 Entering Passive Mode (%u,%u,%u,%u,%u,%u).\r\n",dataIp[0], dataIp[1], dataIp[2],dataIp[3],dataPort >> 8,dataPort & 255);
  }
  //
  //  PORT - Data Port
  //
  else if( ! strcmp( command, "PORT" ))
  {
	  if (data){ data.stop(); }
    // get IP of data client
    dataIp[ 0 ] = atoi( parameters );
    char * p = strchr( parameters, ',' );
    for( uint8_t i = 1; i < 4; i ++ )
    {
      dataIp[ i ] = atoi( ++ p );
      p = strchr( p, ',' );
    }
    // get port of data client
    dataPort = 256 * atoi( ++ p );
    p = strchr( p, ',' );
    dataPort += atoi( ++ p );
    if( p == NULL )
      { client.print("501 Can't interpret parameters\r\n"); }
    else
    {
		  client.print("200 PORT command successful\r\n");
    }
  }
  //
  //  STRU - File Structure
  //
  else if( ! strcmp( command, "STRU" ))
  {
    if( ! strcmp( parameters, "F" ))
     { client.print("200 F Ok\r\n"); }
    else
     { client.print("504 Only F(ile) is suported\r\n"); }
  }
  //
  //  TYPE - Data Type
  //
  else if( ! strcmp( command, "TYPE" ))
  {
    if( ! strcmp( parameters, "A" ))
      { client.print("200 TYPE is now ASII\r\n"); }
    else if( ! strcmp( parameters, "I" ))
      { client.print("200 TYPE is now 8-bit binary\r\n"); }
    else
      { client.print("504 Unknow TYPE\r\n"); }
  }

  ///////////////////////////////////////
  //                                   //
  //        FTP SERVICE COMMANDS       //
  //                                   //
  ///////////////////////////////////////

  //
  //  ABOR - Abort
  //
  else if( ! strcmp( command, "ABOR" ))
  {
    abortTransfer();
    client.print("226 Data connection closed\r\n");
  }
  //
  //  DELE - Delete a File
  //
  else if( ! strcmp( command, "DELE" ))
  {
    char path[ FTP_CWD_SIZE ];
    if( strlen( parameters ) == 0 )
      { client.print("501 No file name\r\n"); }
    else if( makePath( path ))
    {
      if( ! FTP_T_Watch->sdCard.exists( path ))
        { client.printf("550 File %s not found\r\n", parameters); }
      else
      {
        if( FTP_T_Watch->sdCard.remove( path ))
          { client.printf("250 Deleted %s\r\n", parameters); }
        else
          { client.printf("450 Can't delete %s\r\n", parameters); }
      }
    }
  }
  //
  //  LIST - List 
  //
  else if( ! strcmp( command, "LIST" ))
  {
    if(!dataConnect())
    {
      client.print("425 No data connection\r\n");
      FTP_DEBUG_LOG("FTP Server: No data connection for LIST command");
    }
    else
    {
      client.print("150 Accepted data connection\r\n");
      uint16_t nm = 0;
      File32 dir=FTP_T_Watch->sdCard.open(cwdName);
      if((!dir)||(!dir.isDirectory()))
        { client.printf("550 Can't open directory %s\r\n", cwdName); }
      else
      {
        File32 file = dir.openNextFile();
        while( file)
        {
          String fs;
          char filename[255] = {0};
          file.getName(filename, sizeof(filename)-1);
    			//fn.remove(0, strlen(cwdName));        // No longer in 5.1.0 needed file.name returns name without "/"
          //if(fn[0] == '/') fn.remove(0, 1);     // No longer in 5.1.0 needed file.name returns name without "/"
          fs = String(file.size());
        
  			  FTP_DEBUG_LOG("File Name = %s", filename);

          char timePrnt[16]={0};
          
          uint16_t time1=0, date1=0;
          file.getModifyDateTime(&date1, &time1);
          DateTime fileDate1 = ConvertSdFatPackedFileDateTime(date1, time1);
          
          snprintf(timePrnt, sizeof(timePrnt),"%s %02u %02u:%02u ",
            FTP_Months[fileDate1.month()-1],
            fileDate1.day() % 100,
            fileDate1.hour() % 100,
            fileDate1.minute() % 100);

          if (file.isDirectory())
          {
            // -rw-rw-rw- 1 user group 0 Feb 9 09:38\ file.txt
            data.printf("drw-r--r-- 1 0 0 0 %s %s\r\n", timePrnt, filename);
          }
          else
          {
            // -rw-rw-rw- 1 user group 123456678 Feb 9 09:38\ file.txt
            data.printf("-rw-r--r-- 1 0 0 %s %s %s\r\n", fs.c_str(), timePrnt, filename);
          }

          nm ++;
          file = dir.openNextFile();
        }
        client.printf("226 %u matches total\r\n", nm);
      }
      data.stop();
    }
  }
  //
  //  MLSD - Listing for Machine Processing (see RFC 3659)
  //
  else if( ! strcmp( command, "MLSD" ))
  {
    if( ! dataConnect())
    {
      client.print("425 No data connection MLSD\r\n");
      FTP_DEBUG_LOG("FTP Server: No data connection for MLST command");
    }
    else
    {
	    client.print("150 Accepted data connection\r\n");
      uint16_t nm = 0;
      File32 dir= FTP_T_Watch->sdCard.open(cwdName);
      if((!dir)||(!dir.isDirectory()))
        { client.printf("550 Can't open directory %s\r\n", cwdName ); }
      else
      {
        File32 file = dir.openNextFile();
        while( file)
    		{
    			String fs;
          char filename[255] = {0};
          file.getName(filename, sizeof(filename) - 1);
          String fn(filename);
    			fn.remove(0, strlen(cwdName));
          if(fn[0] == '/') fn.remove(0, 1);
          fs = String(file.size());

          char timePrnt[16]={0};
          uint16_t time=0, date=0;
          file.getModifyDateTime(&date, &time);
          DateTime fileDate = ConvertSdFatPackedFileDateTime(date, time);

          snprintf(timePrnt, sizeof(timePrnt), "%04u%02u%02u%02u%02u%02u",
             fileDate.year() % 10000,
             fileDate.month() % 100,
             fileDate.day() % 100,
             fileDate.hour() % 100,
             fileDate.minute() % 100,
             fileDate.second() % 100);

          if(file.isDirectory()){
            data.printf( "Type=dir;Size=%s;modify=%s; %s\r\n", fs.c_str(), timePrnt, fn.c_str());
          } else {
            data.printf( "Type=file;Size=%s;modify=%s; %s\r\n", fs.c_str(), timePrnt, fn.c_str());
          }
          nm++;
          file = dir.openNextFile();
        }
        client.printf("226 options: -a -l\r\n226 %u matches total\r\n", nm);
      }
      data.stop();
    }
  }
  //
  //  NLST - Name List 
  //
  else if( ! strcmp( command, "NLST" ))
  {
    if( ! dataConnect())
      client.print("425 No data connection\r\n");
    else
    {
      client.print("150 Accepted data connection\r\n");
      uint16_t nm = 0;
      File32 dir= FTP_T_Watch->sdCard.open(cwdName);
      if( !FTP_T_Watch->sdCard.exists( cwdName ))
        client.printf("550 Can't open directory %s\r\n", parameters);
      else
      {
        File32 file = dir.openNextFile();
        char fn[255] = {0};
        file.getName(fn, sizeof(fn) - 1);
        while( file)
        {
          data.printf("%s\r\n", fn);
          nm ++;
          file = dir.openNextFile();
        }
        client.printf("226 %u matches total\r\n", nm);
      }
      data.stop();
    }
  }
  //
  //  NOOP
  //
  else if( ! strcmp( command, "NOOP" ))
  {
    client.print("200 Zzz...\r\n");
  }
  //
  //  RETR - Retrieve
  //
  else if( ! strcmp( command, "RETR" ))
  {
    char path[ FTP_CWD_SIZE ];
    if( strlen( parameters ) == 0 )
      { client.print("501 No file name\r\n"); }
    else if( makePath( path ))
	  {
		  file = FTP_T_Watch->sdCard.open(path, FILE_READ);
      if( !file)
        { client.printf("550 File %s not found\r\n", parameters); }
      else if( !file )
        { client.printf("450 Can't open %s\r\n", parameters); }
      else if( ! dataConnect())
        { client.print("425 No data connection\r\n"); }
      else
      {
		    FTP_DEBUG_LOG("FTP: Sending %s",parameters);

        client.printf("150 Connected to port %u\r\n150 %u bytes to download\r\n", dataPort,file.size());
        millisBeginTrans = millis();
        bytesTransfered = 0;
        transferStatus = 1;
      }
    }
  }
  //
  //  STOR - Store
  //
  else if( ! strcmp( command, "STOR" ))
  {
    char path[ FTP_CWD_SIZE ];
    if( strlen( parameters ) == 0 )
      { client.print("501 No file name\r\n"); }
    else if( makePath( path ))
    {
		  file = FTP_T_Watch->sdCard.open(path, O_RDWR | O_CREAT | O_TRUNC);
      file.timestamp(T_CREATE | T_ACCESS | T_WRITE, FTP_T_Watch->currentRtcTimestamp.year(),
        	FTP_T_Watch->currentRtcTimestamp.month(),
          FTP_T_Watch->currentRtcTimestamp.day(),
          FTP_T_Watch->currentRtcTimestamp.hour(),
          FTP_T_Watch->currentRtcTimestamp.minute(),
          FTP_T_Watch->currentRtcTimestamp.second());

      if( !file)
        { client.printf("451 Can't open/create %s\r\n", parameters); }
      else if( ! dataConnect())
      {
        client.print("425 No data connection\r\n");
        file.close();
      }
      else
      {
        FTP_DEBUG_LOG( "FTP: Receiving %s",parameters);

        client.printf("150 Connected to port %u\r\n", dataPort);
        millisBeginTrans = millis();
        bytesTransfered = 0;
        transferStatus = 2;
      }
    }
  }
  //
  //  MKD - Make Directory
  //
  else if( ! strcmp( command, "MKD" ))
  {
    FTP_DEBUG_LOG("FTP: MKD P=%s",parameters);
    FTP_DEBUG_LOG("FTP: CWD=%s",cwdName);
    
    String dir;

    if (!strcmp(cwdName,"/")) // avoid "\\newdir"
    {
      dir = String("/") + parameters;
    }
    else
    {
      dir = String(cwdName) +"/" + parameters;
    }

    FTP_DEBUG_LOG("try to create %s",dir.c_str());

    if (FTP_T_Watch->sdCard.mkdir(dir.c_str()))
    {
      client.printf("257 \"%s\" Directory successfully created\r\n" , parameters);  
    }
    else
    {
	    client.printf("502 Can't create \"%s\"\r\n", parameters);  
    }
  }
  //
  //  RMD - Remove a Directory 
  //
  else if( ! strcmp( command, "RMD" ))
  {
    FTP_DEBUG_LOG("FTP: RMD %s",parameters);
    FTP_DEBUG_LOG("FTP: CWD=%s",cwdName);

    String dir;

    if (!strcmp(cwdName,"/")) // avoid "\\newdir"
    {
      dir = String("/") + parameters;
    }
    else
    {
      dir = String(cwdName) +"/" + parameters;
    }
    
    if (FTP_T_Watch->sdCard.rmdir(dir.c_str()))
    {
      client.print("250 RMD command successful\r\n");  
    }
    else
    {
	    client.printf("502 Can't delete \"%s\"\r\n", parameters);
    }
  }
  //
  //  RNFR - Rename From 
  //
  else if( ! strcmp( command, "RNFR" ))
  {
    buf[ 0 ] = 0;
    if( strlen( parameters ) == 0 )
      { client.print("501 No file name\r\n"); }
    else if( makePath( buf ))
    {
      if( ! FTP_T_Watch->sdCard.exists( buf ))
        { client.printf("550 File %s not found\r\n", parameters); }
      else
      {
        client.print("350 RNFR accepted - file exists, ready for destination\r\n");     
        rnfrCmd = true;
      }
    }
  }
  //
  //  RNTO - Rename To 
  //
  else if( ! strcmp( command, "RNTO" ))
  {  
    char path[ FTP_CWD_SIZE ];
  
    if( strlen( buf ) == 0 || ! rnfrCmd )
      { client.print("503 Need RNFR before RNTO\r\n"); }
    else if( strlen( parameters ) == 0 )
      { client.print("501 No file name\r\n"); }
    else if( makePath( path ))
    {
      if( FTP_T_Watch->sdCard.exists( path ))
        { client.printf("553 %s already exists\r\n", parameters); }
      else
      {          
        if( FTP_T_Watch->sdCard.rename( buf, path ))
          { client.print("250 File successfully renamed or moved\r\n"); }
        else
				  { client.print("451 Rename/move failure\r\n"); }
      }
    }
    rnfrCmd = false;
  }

  ///////////////////////////////////////
  //                                   //
  //   EXTENSIONS COMMANDS (RFC 3659)  //
  //                                   //
  ///////////////////////////////////////

  //
  //  FEAT - New Features
  //
  else if( ! strcmp( command, "FEAT" ))
  {
    client.print("211 Extensions suported:\r\n MLSD\r\n211 End.\r\n");
  }
  //
  //  MDTM - File Modification Time (see RFC 3659)
  //
  else if (!strcmp(command, "MDTM"))
  {
	  client.print("550 Unable to retrieve time\r\n");
  }

  //
  //  SIZE - Size of the file
  //
  else if( ! strcmp( command, "SIZE" ))
  {
    char path[ FTP_CWD_SIZE ];
    if( strlen( parameters ) == 0 )
     { client.print("501 No file name\r\n"); }
    else if( makePath( path ))
	  {
		  file = FTP_T_Watch->sdCard.open(path, FILE_READ);
      if(!file)
        { client.printf("450 Can't open %s\r\n", parameters); }
      else
      {
        client.printf("213 %u\r\n", file.size());
        file.close();
      }
    }
  }
  //
  //  SITE - System command
  //
  else if( ! strcmp( command, "SITE" ))
  {
      client.printf("500 Unknow SITE command %s\r\n", parameters);
  }
  //
  //  Unrecognized commands ...
  //
  else
  {
    client.print("500 Unknow command\r\n");
  }
  return true;
}

boolean FtpServer::dataConnect()
{
  unsigned long startTime = millis();

  if (!data.connected())
  {
    // Wait 5s till not connected
    while (!dataServer.hasClient() && ((millis() - startTime) < 5000))
	  {
		  delay(1);
	  }

    if (dataServer.hasClient())
    {
		  data.stop();
		  data = dataServer.available();

		  FTP_DEBUG_LOG("FTP: ftpdataserver client....");
	  }
  }

  return data.connected();

}

boolean FtpServer::doRetrieve()
{
	//int16_t nb = file.readBytes((uint8_t*) buf, FTP_BUF_SIZE );
	int16_t nb = file.readBytes(buf, FTP_BUF_SIZE);
  if( nb > 0 )
  { 
    data.write((uint8_t*) buf, nb );
    bytesTransfered += nb;
    return true;
  }
  closeTransfer();
  return false;
}

unsigned long count=0;
boolean FtpServer::doStore()
{
  int16_t nb=0;
  
  nb = data.readBytes((uint8_t*) buf, FTP_BUF_SIZE );

  if( nb > 0 )                // As long as there is data, write it to the file
  {
    file.write((uint8_t*) buf, nb );
    bytesTransfered += nb;
    return true;
  }

  file.timestamp(T_CREATE | T_ACCESS | T_WRITE, FTP_T_Watch->currentRtcTimestamp.year(),
        	FTP_T_Watch->currentRtcTimestamp.month(),
          FTP_T_Watch->currentRtcTimestamp.day(),
          FTP_T_Watch->currentRtcTimestamp.hour(),
          FTP_T_Watch->currentRtcTimestamp.minute(),
          FTP_T_Watch->currentRtcTimestamp.second());

  FTP_DEBUG_LOG("FTP: STOR Last data bytes received, close connection");
  closeTransfer();            // IF there is no filedata, close the transfer
  return false;
}

void FtpServer::closeTransfer()
{
  uint32_t deltaT = (int32_t) ( millis() - millisBeginTrans );
  client.printf("226 File successfully transferred\r\n226 %u ms, %3.2f kbytes/s\r\n",deltaT, ((float)bytesTransfered) / deltaT);

  file.close();
  data.stop();
}

void FtpServer::abortTransfer()
{
  if( transferStatus > 0 )
  {
    file.close();
    data.stop(); 
    client.print("426 Transfer aborted\r\n");

    FTP_DEBUG_LOG( "FTP: Transfer aborted!") ;
  }
  transferStatus = 0;
}

// Read a char from client connected to ftp server
//
//  update cmdLine and command buffers, iCL and parameters pointers
//
//  return:
//    -2 if buffer cmdLine is full
//    -1 if line not completed
//     0 if empty line received
//    length of cmdLine (positive) if no empty line received 

int8_t FtpServer::readChar()
{
  int8_t rc = -1;

  if( client.available())
  {
    char c = client.read();

    if( c == '\\' )
    {
      c = '/';
    }
    if( c != '\r' )
    {
      if( c != '\n' )
      {
        if( iCL < FTP_CMD_SIZE )
          cmdLine[ iCL ++ ] = c;
        else
          rc = -2; //  Line too long
      }
      else
      {
        cmdLine[ iCL ] = 0;
        command[ 0 ] = 0;
        parameters = NULL;
        // empty line?
        if( iCL == 0 )
          rc = 0;
        else
        {
          rc = iCL;
          // search for space between command and parameters
          parameters = strchr( cmdLine, ' ' );
          if( parameters != NULL )
          {
            if( parameters - cmdLine > 4 )
            {
              rc = -2; // Syntax error
            }
            else
            {
              memcpy( &command[0], cmdLine, parameters - cmdLine );
              command[ parameters - cmdLine ] = 0;
              
              while( * ( ++ parameters ) == ' ' );
            }
          }
          else if( strlen( cmdLine ) > 4 )
           { rc = -2; } // Syntax error
          else
            { strncpy(command, cmdLine, sizeof(command)); }
          iCL = 0;
        }
      }
    }
    if( rc > 0 )
    {
      for( uint8_t i = 0 ; i < strlen( command ); i ++ )
      {
        command[ i ] = toupper( command[ i ] );
      }
    }
    if( rc == -2 )
    {
      iCL = 0;
      client.print("500 Syntax error\r\n");
    }
  }
  return rc;
}

// Make complete path/name from cwdName and parameters
//
// 3 possible cases: parameters can be absolute path, relative path or only the name
//
// parameters:
//   fullName : where to store the path/name
//
// return:
//    true, if done

boolean FtpServer::makePath( char * fullName )
{
  return makePath( fullName, parameters );
}

boolean FtpServer::makePath( char * fullName, char * param )
{
  if( param == NULL )
   { param = parameters; }
    
  // Root or empty?
  if( strcmp( param, "/" ) == 0 || strlen( param ) == 0 )
  {
    strcpy( fullName, "/" );
    return true;
  }

  // If relative path, concatenate with current dir
  if( param[0] != '/' ) 
  {
    strcpy( fullName, cwdName );
    if( fullName[ strlen( fullName ) - 1 ] != '/' )
      { strncat( fullName, "/", FTP_CWD_SIZE ); }
    strncat( fullName, param, FTP_CWD_SIZE );
  }
  else
  {
    strcpy( fullName, param );
  }
  
  // If ends with '/', remove it
  uint16_t strl = strlen( fullName ) - 1;
  if( fullName[ strl ] == '/' && strl > 1 )
    { fullName[ strl ] = 0; }
  if( strlen( fullName ) < FTP_CWD_SIZE )
    { return true; }
  
  client.print("500 Command line too long\r\n");
  return false;
}

// Calculate year, month, day, hour, minute and second
//   from first parameter sent by MDTM command (YYYYMMDDHHMMSS)
//
// parameters:
//   pyear, pmonth, pday, phour, pminute and psecond: pointer of
//     variables where to store data
//
// return:
//    0 if parameter is not YYYYMMDDHHMMSS
//    length of parameter + space

uint8_t FtpServer::getDateTime( uint16_t * pyear, uint8_t * pmonth, uint8_t * pday,
                                uint8_t * phour, uint8_t * pminute, uint8_t * psecond )
{
  char dt[ 15 ];

  // Date/time are expressed as a 14 digits long string
  //   terminated by a space and followed by name of file
  if( strlen( parameters ) < 15 || parameters[ 14 ] != ' ' )
    return 0;
  for( uint8_t i = 0; i < 14; i++ )
    if( ! isdigit( parameters[ i ]))
      return 0;

  strncpy( dt, parameters, 14 );
  dt[ 14 ] = 0;
  * psecond = atoi( dt + 12 ); 
  dt[ 12 ] = 0;
  * pminute = atoi( dt + 10 );
  dt[ 10 ] = 0;
  * phour = atoi( dt + 8 );
  dt[ 8 ] = 0;
  * pday = atoi( dt + 6 );
  dt[ 6 ] = 0 ;
  * pmonth = atoi( dt + 4 );
  dt[ 4 ] = 0 ;
  * pyear = atoi( dt );
  return 15;
}

// Create string YYYYMMDDHHMMSS from date and time
//
// parameters:
//    date, time 
//    tstr: where to store the string. Must be at least 15 characters long
//
// return:
//    pointer to tstr

char * FtpServer::makeDateTimeStr( char * tstr, uint16_t date, uint16_t time )
{
  sprintf( tstr, "%04u%02u%02u%02u%02u%02u",
           (( date & 0xFE00 ) >> 9 ) + 1980, ( date & 0x01E0 ) >> 5, date & 0x001F,
           ( time & 0xF800 ) >> 11, ( time & 0x07E0 ) >> 5, ( time & 0x001F ) << 1 );            
  return tstr;
}

DateTime FtpServer::ConvertSdFatPackedFileDateTime(uint16_t date, uint16_t time)
{
  uint8_t day = date & 31;
  date >>= 5;
  uint8_t month = date & 15;
  date >>= 4;
  uint16_t year = 1980 + date;

  uint8_t second = time & 31;
  time >>= 5;
  uint8_t minute = time & 63;
  time >>= 6;
  uint8_t hour = time & 31;

  return DateTime(year, month, day, hour, minute, second);
}