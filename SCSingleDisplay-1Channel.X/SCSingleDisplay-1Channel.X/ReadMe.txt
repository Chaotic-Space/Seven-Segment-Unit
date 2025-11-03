V1 is the most basic instrument with single 8 digit bi-colour display, single
sensor (12 bit resolvable analog output sensor MPX5500 connected using the FRC
connector provided for connecting the ADC board.

Diameter measurement, ovality measurement are provided features.
Default operating mode is single channel. This can be extended to 'n' channel
auto-recaller.
Upto 8 program storage facility is provided. (i.e. eight different plugs can be
used without re-calibration).

Default mode is auto-data-save (Air is continuously on with data being saved
within fixed(settable) time interval once plug is inserted into the object.

Readings can be saved with time stamp to a 100K EEPROM provided on board.

One reading:
1) Program number : 1
2) Component value : 4
3) Accept/Reject/Rework status : 1
4) Time Stamp : DDMMYY + HHMMSS : 6
5) Checksum : 2
-----------------
14 bytes

So 100k bytes == 100/21 == 7000 readings.

Unlock IOWrite with 0xD8 to CPU.CCP

-------------------------------------------------
Set master : Specific value of master
Tolerance limits : Set in microns. Beyond these limits the component is rejected.
Calibration values : Calibration is carried out for these specified values.

1.2.3.4.5.6.7.
*c  1   .   2   .   3   .   4   .   5   .   6   .   7   .
k   0   1   2   3   4   5   6   7   8   9   10  11  12  13
j   80  80  80  20

1-2_3-3-

*c  1   -   2   _   3   -   3   -
j   80  40  40  40  20  20  20  10
-------------------------------------------------

operating modes are:
ID ( Line 1 is component 1 ID, Line 2 is component 2 ID )
//OD ( Line 1 is component 1 OD, Line 2 is component 2 OD )

Min  ( Line1 shows Component1 min, Line2 shows component2 min )
Max  ( Line1 shows Component1 max, Line2 shows component2 max )
Difference (Line1 shows Component1 max-min, Line2 shows component2 max-min)
TIR ( Average of ID/OD Line1 == Component1 Line2 == Component2)
-------------------------------------------------
Switch ID/OD on the fly? Maintain separate ID/OD calibration?

configuration is :
base, usl, lsl, upper master, lower master in float. = 20 bytes/channel
id od selection in char = 1 byte per program
active channels in char.= 1 byte per program
checksum in unsigned int = 2 bytes per program
------------------------------------------
44 bytes per program for two channels.
84 bytes per program for four channels.

8 programs for 2 channels = 352 bytes
5 programs for 4 channels = 420 bytes.

Calibration is:
two bytes for span per channel
two bytes for zero per channel
2 bytes checksum per program
--------------------------------------
10 bytes per program for 2 channels
20 bytes per program for 4 channels

8 programs for 2 channels = 80 bytes
5 programs for 4 channels = 100 bytes.

So for 2 channels, 8 programs EEPROM required = 352 + 80 = 432 bytes.


Custom message type:
Lower four bits indicate which display to blink.
Upper four bits decide actual message type: MESSAGE/WARNING/ERROR

---------------------------
Program->Channel?
Channel->Program?

Channel1 ProgramX
Channel2 ProgramY

Program ==
    ID/OD/Min/Max/Difference/TIR        : Unsigned char     1
    Higher Master                       : Float             4
    Lower Master                        : Float             4
    Base Value/Specific value           : Float             4
    Upper Limit                         : Float             4
    Lower Limit                         : Float             4
    Span                                : Unsigned int      2
    Zero                                : Unsigned int      2
    CRC                                 : Unsigned int      2
-------------------------------------------------------------
                                                           27
-------------------------------------------------------------

1) Changed names for program setting based on inputs from Avinash
2) Changed names for Calibration based on inputs from Avinash