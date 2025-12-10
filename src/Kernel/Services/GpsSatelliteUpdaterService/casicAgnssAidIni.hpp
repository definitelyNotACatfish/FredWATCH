/************************************************************
Only for reference.
This demo demostrate how to establish INI data packet. Please refer to CASIC Protocol Specification for detailed AID_INI format.

*************************************************************/

#ifndef CASIC_AGNSS_AIDINI_H
#define CASIC_AGNSS_AIDINI_H

// Position Struct
typedef struct
{
	double 							lat;		// latitude: positve nuber = North: negative nuber = South
	double 							lon;		// logitude: positve nuber = East: negative nuber = West
	double 							alt;		// altitude. If this parameter is not clear, you can set to 0.
	int								valid;
} POS_LLA_STR;

// Time struct( UTC time )
typedef struct
{
	int								valid;		// Validity. 1 = valid.
	int								year;
	int								month;
	int								day;
	int								hour;
	int								minute;
	int								second;
	float							ms;

} DATETIME_STR;

// Assisted information
typedef struct  
{
	double							xOrLat, yOrLon, zOrAlt;
	double							tow;
	float							df;
	float							posAcc;
	float							tAcc;
	float							fAcc;
	unsigned int					res;
	unsigned short int				wn;
	unsigned char					timeSource;
	unsigned char					flags;

} AID_INI_STR;

/*************************************************************************
Name: casicAgnssAidIni
Function: Convert assited time and position to Binary format and output.
Input: dateTime, lla
Output: aidIniMsg[66], character array, assisted data packet, fixed length
*************************************************************************/
void casicAgnssAidIni(DATETIME_STR dateTime, POS_LLA_STR lla, char aidIniMsg[66]);

#endif
