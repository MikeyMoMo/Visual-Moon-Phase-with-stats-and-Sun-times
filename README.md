# Visual-Moon-Phase-with-stats-and-Sun-times
This is mostly a visualization of the moon phase and a tutorial on sprite invisible-color usage and rotation of sprite usage.  Updated to version 2.0+ to include Parallactic Angle for face rotation based on time, latitude & longitude.  Updated for minor timing corrections and for display and Serial monitor cleanup.  The maximum inaccuracy I have seen between this and https://www.timeanddate.com/moon/phases/ is 15 minutes.  Usually about half that.  Good enough!!  SHIP IT!!!

Version 2.40 has minor UI changes but the big update is added Sun and Moon Eclipse date predictions.  This is only available from the Serial Monitor.  Enter E from the Serial Monitor or a program like PuTTY and you will receive sun and moon eclipse predictions by date and time.  Noted will be if it is visible for you are your Latitude and Longitude.
Enter ? on the Serial Monitor for a list of all available functions.

Now, back to our regularly scheduled ReadMe information...

Moon Display

The moon display shows:

• Current lunar altitude (height in the sky from east to west, by arrow)

• Current lunar azimuth (compass direction from your location by 8 cardinal compass positions)

• Visibility status (If you should be able to see it if the sun is not blocking it out)

• Lunar phase information

The arrow represents the Moon's progress through its complete sky cycle.

The numbers coming back from the library code repeat for rising and setting moon locations so a history has to be kept of the altitude going up or down and that number assigned to a quadrant of the sky.  There are 4 quadrants:
Quadrant 0: Rise → Maximum altitude
Quadrant 1: Maximum altitude → Set
Quadrant 2: Set → Minimum altitude
Quadrant 3: Minimum altitude → Rise

Maximum and minimum altitudes are calculated from observer latitude and lunar declination rather than being accumulated over time, allowing correct values immediately after boot.

See the pictures, below, for a better idea what this does.  It was created as a simple little moon phase display.  It then got a moving starfield behind the moon.  It then got a little 2-button menu (not using a library).  The moon is inserted and rotated using the Parallactic Angle so the moon will look like it does at any latitude & longitude using an invisible color (black) to cut off the four corners of the jpg then that is put onto another sprite (with rotation) that has a randomly created, slowly scrolling starfield on it. There are multiple sizes and color (pale blue, pale red, white and grey) of stars to make it look somewhat realistic and they scroll to the left as new stars come on from the right.  New stars are created off screen so they scroll on, no pop on.  That makes is a little bit more realistic.

The program gets the time of day and uses DST rules for any place on earth.  The moon can be turned on and off.  I just did that to see the entire starfield.  It also has a 3-item menu that will show you the next four major phases of the moon and sun rise and set times for your location and time.  You can turn the moon on and off with that menu, too.  You probably won't want to do that unless you really love seeing my fake star field scroll by every 10 seconds.  Let me see someone do that with the real moon!!  To enter the menu, press both buttons at once.  You have 50 ms to get the second one down after pressing the first one, else it turns into a brightness setting.

Now, you might notice that the rise time in the picture, below, is yellow.  That's rarer than white.  It is normally white.  Here's what the color means.  If the Rise or Set time happens more than 24 hours from how, I turn the label and time yellow to show that it is not going to happen today.  This usually means that the moon just rose or set and the next event is more than 24 hours away.  This condition can happen for about 1 hour each day.  Otherwise, the time is in white.  I do the same color coding for the moon set time.  Please do not adjust your set.

Also, as expected, I place one of the 7 moon states on the bottom line of the display.  This alternates with brightness when you press a button (top for brighter, bottom for dimmer).  That brightness value is saved in Preferences and repeated tomorrow for the same hour.  To get the menu, press both buttons at once.  In the menu, press the bottom button to step through the menu (it is circular) and the top button to execute the selected selection.  After 15 seconds of not pressing anything, it will time out and return to the moon info screen.  While you have a menu showing, time is still being kept but the display is not updated.  As soon as you exit, it will update.

The program takes about 700MB of spiffs (in the format of LittleFS) to store the moon images so after you compile and startup the program to format the spiffs/LittleFS partition, do a data folder upload to get the moon images.  As has been pointed out to me, there is a lot of similar pictures and I could pare it down but for the small space it takes, I am not going to do that for now.  Maybe soon.  You can if you wish, of course.  That complaint came in about 25 years ago when this was a VB program for PCs.  It was not a big enough concern then, either.  Disk storage is cheap and huge and network speeds are fast.  When you compile, the partitions.csv in the sketch folder will be used (Thankfully, that was finally fixed) and create a large SPIFFS/LittleFS partition for loading the area with the moon phases in the data folder.  It really is LittleFS so don't load it as SPIFFS.  It won't blow up, but you won't have a moon face.

Note that some display items appear only after up to 5 or up to 10 minutes because historical data must be obtained, espeically for the moon altitude.  Stay tuned.  They should appear shortly.

If there is any problem with that or any other part of this little toy program, please let me know.  

Mikey the Midnight Coder

![MP Main](https://github.com/user-attachments/assets/5a652f26-739e-4a17-aacf-2e4484025942)
<img width="200" height="100" alt="NewMoonClock" src="https://github.com/user-attachments/assets/4b9d2421-13c6-4a6b-97aa-348b4730d942" />
![Phases](https://github.com/user-attachments/assets/beb41764-c65c-48c0-ae8f-854e0718ca39)
![Sun Info](https://github.com/user-attachments/assets/ccb0a1a8-243c-4e80-9cd9-4913d3873078)
![Menu](https://github.com/user-attachments/assets/03ec1185-ab6f-421a-a286-1126676a243b)

