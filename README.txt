CAMPUS RIDE-SHARING SYSTEM
==========================

Build and run
    Linux   :  make            then  ./rideshare
    Windows :  mingw32-make    then  .\rideshare.exe
    (make clean removes the build files; the .txt data files are kept)

Files
    ride.h        header: #define constants, structures, function prototypes
    users.c       keyboard input, string functions, Register, Login
    rides.c       Create a Ride, Find Rides, My Rides
    bookings.c    booking and cancelling seats
    main.c        Starting Menu, Main Menu, Logout, Exit
    libride.so    dynamic library made from users.c rides.c bookings.c
                  (libride.dll on Windows)
    users.txt     regid|name|email|phone|password (starts empty; register in the app)
    rides.txt     R101|creator|from|to|date|time|vehicle|total|left|fare|status|description
    bookings.txt  R101|regid      (one line = one booked seat)

Find Rides commands:  B <id> book   I <id> show one ride   S <place> search
My Rides command:     C <id> cancel your ride or your booking

Data files are included empty so no personal or demo login details are published.
Register a new account when running the application.
