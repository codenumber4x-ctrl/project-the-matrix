# 0018. World view inside our own program

**Status:** proposed. The owner has approved adding a World view. This page is about how.

**Problem:** The robot must step through a realistic room or street, seeing and hearing. What
draws it, and what moves it?

**Options:**

| Option | For | Against |
|---|---|---|
| Unreal Engine | Very fine moving pictures | Its own licence, not an open-source one. Pictures are made for the eye, not as measurements. A second large program to connect |
| Godot | Open source, small | Same measurement problem, and no link to our result files |
| Our engine, with ParaView and Mitsuba 3 | One run, one file, and values that agree with Results. Light is traced physically | Slower. Moving around looks plain until a picture is made |

**Choice:** Our engine moves everything. ParaView draws the quick view, and Mitsuba 3 makes
realistic pictures and the robot's eye pictures.

**Reason:** The robot reacts to what it sees, so its pictures must be measurements. We also
do not need real time.

**Cost:** Long runs need a cluster or graphics card. Scenes can still be exported as OpenUSD
for use in other programs.
