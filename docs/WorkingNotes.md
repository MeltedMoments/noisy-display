# NoisyProject working notes

## Idea

Measure ambient noise in the alley and provide a simple visual indication
of sustained noise level.

Initial goal is not calibrated/legal dBA measurement. The first prototype
should detect relative sound level and show something like:

quiet -> acceptable -> getting loud -> too loud

No audio recording or storage.

## Why

Small experimental project for:
- learning ESP32 / embedded programming
- sensors and physical-world inputs
- LED/display outputs
- eventual preparation for watermill monitoring/automation

## Hardware

### ESP32-S3
- ESP32-S3 N16R8
- 16 MiB flash
- 8 MiB PSRAM
- PlatformIO / Arduino framework
- onboard NeoPixel: GPIO 48
- BOOT button: GPIO 0

### Microphone
- 2 x INMP441
- I2S
- not yet tested

### Display
- 2 x 8-pixel WS2812B sticks
- not yet tested

### Other bits
- AHT20 temperature/humidity sensor
- DHT22 module
- Trinket M0
- Grove LED bar

## 20260910

### ESP32 start up
- PlatformIO build/upload works
- USB serial connection is currently slow/unreliable
- temporary long startup delay needed to see setup() output
- TODO investigate USB/serial configuration

### Memory
- 16 MiB flash detected
- ~388 KiB internal heap
- ~8 MiB PSRAM
- tested 1 MiB PSRAM allocation/free successfully
- experiments/memory_test.cpp

### GPIO
- BOOT button read successfully using INPUT_PULLUP
- pressed = LOW

### Onboard NeoPixel
- Adafruit NeoPixel library
- GPIO 48
- colour changing works
- button cycles through colours
- experiments/onboard_pixel_test.cpp

### Timing
- experimented with millis()
- non-blocking periodic work instead of delay(): heartbeat
- looked at button edge detection and debounce

### I2C / AHT20
- SDA GPIO 8
- SCL GPIO 9
- I2C scanner detects device at 0x38
- experiments/i2c_scan.cpp

### next time
- Read AHT20 temperature/humidity.
- Explore what the AHT20 library is doing over I2C.
- Investigate ESP32 USB/serial startup behaviour.
- Try Wokwi simulation.
- When soldering supplies arrive:
   - solder 8-pixel NeoPixel stick
   - solder INMP441
   - start actual sound-level experiments.

## 20260911
- okay stop fussing about the lack of soldering equipment, plenty to do in the meantime.
- these workingnotes started, first part by chat, but we'll use the same format that I used in migtool from here on in. That seems to work well
- today: read the aht20 and install wokwi

### notes
- aht20 gave me hell, but it was because it wasn't getting power correctly. using F-F connectors finally got it working
- but I learnt a bit more about my multimeter.
- big clue: Finally the little green light on the aht20 lit up

    -  Is it powered?
    -  Is ground common?
    -  Are the signal lines electrically sensible?
    -  Can the bus see the device?
    -  Does the library/protocol work?
    -  Is the application logic correct?

- messing around with wokwi, seems like it will be pretty useful
    - needed to add these flags to .ini to make it work (but now hangs on real board)
```
build_flags = 
    -DBOARD_HAS_PSRAM
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1    
```

### eod
- managed to read the AHT20 from the ESP when directly connected. Prob need new breadboards?
- got a rudimentary pixel display for some fake data in wokwi
- needs improving
    - show-pixels() is off-by one. need to think it through properly, not all 8 lights shown when level 8. 
    - better algorithm to figure out the level-divisor (needs max, min and divisble into 8)

### next time
- prob starting to need some project organisation
- start a git repo
- fix the current version of NoisyDisplay
- Clean up show_pixels() so it always clears the strip first and then lights exactly level pixels.
- Replace the big if/else threshold ladder with a calculation from 0–100 to 1–8.
- Then make the fake input more realistic — values bouncing around like 48, 52, 49, 55, 53... — and watch the LEDs flicker annoyingly.

## 20260912
- fairly irritated attempt at making headpins with silver-filled wire. Hopefully cleaning the oxycons will solve my problems
- cleaned up neopixel_test 

### eod
- played around with smoothing the data
- simple moving average, 4 readings neopixel-sma-test.cpp
- current one using exponential moving average with Rise and Fall factors 

### next time
- prob starting to need some project organisation
- start a git repo
- figure out breadboard: how to measure
- shopping list
    - krimpkous
    - breadboard?

## 20260913
- a few hours spare
- implement hysteresis 
- project org
- then grove 16x2 display

## 20260914
- yesterday got the aht20 and 16x2 display working together on the same I2C bus
- needed to remember how to power and use a breadboard!
- esp doesn't need to live on a BB, but use a BB as a bridge
- grove's is connected by duponts, connections are a bit wobbly

- started using arduino String, and also std::min and max()
- heartbeat now displays on the lcd :)

### notes
- oled 
```
OLED signal   ESP32-S3       Purpose        (wire)
---------------------------------------------
VCC           3V3            power          red
GND           GND            ground         black
DIN           GPIO 11        SPI MOSI/data  orange
CLK           GPIO 12        SPI clock      green
CS            GPIO 10        chip select    grey 
DC            GPIO 9         data/command   blue
RST           GPIO 8         reset          purple
```

### eod
- okay nice, oled hooked in as well, now updates temps on oled and lcd
- tiny 8x8 bitmap to actually display a heart as the heartbeat on the oled :)

### next time
- Add history to eg temperature  and display small graph 

## 20260915
- stuff from reichelt should arrive today, and Herman, and BAM too
- anyway, try to implement a "rolling history graph".

### eod
- decided to split the code instead, much saner
- soldering stuff arrived so will hopefully wire stuff up next time

### next time
- move experiments to src/
- try runnable neopixel wokwi experiment, sep from main working code
- get neopixel and microphone working 
- 

## 20260916
- finally managed to change vscode project colours so I know where I am (though colours still need improvement)
- right first thing is to reorg stuff so that I can run the neopixel wokwi demo
- then solder a neopixel
- and try it for real :)

### notes
- moved heartbeat code to heartbeat.cpp, that completes the refactoring
    - hmm, one more improvement: return bool from setup-<display>, and only try to display if we've got one, but maybe next time. 
- moved things around in platformio.ini
    - main project is 'esp32'
    - can run (wokwi) sub-projects neopixel-test (strip_fill_test) and neopixel-wokwi (hysteresis-test)
    ```
    # in project root
    ./wokwi-build neopixel-wokwi  (then open wokwi simulator)
    ```

    - program in the esp32 env is set as default in PIO, so can build and upload as normal
- Start soldering! 

- microphone
```
INMP441       ESP32-S3   (Colour)
VDD    ─────> 3V3         red      
GND    ─────> GND         black       
SCK    ─────> GPIO 17     blue    I²S bit clock
WS     ─────> GPIO 18     yellow  I²S word-select / LR clock
SD     ─────> GPIO 16     green   microphone data -> ESP
L/R    ─────> GND
```

### eod
- neopixel soldered and tested
- microphone soldered and tested
- now need to hook the two together

## 20260917
- Neat new magnetic third hand :)
- okay first thing is to sort out what the min,max numbers mean
    - 16ms samples of the peak/troughs, deltas are what we're interested in

- Apply Root Mean Squared: calculated as the square root of the mean of the squares of a set of values
    - Squaring places a heavier weight on larger spikes or errors, making RMS very sensitive to extreme values

```
RMS
  └─ size of the numbers coming from our microphone

dBFS = decibels relative to Full Scale
  └─ how large that digital signal is relative to
     the largest digital signal the system can represent

dB SPL = decibels Sound Pressure Level
  └─ how large the actual pressure fluctuations in the air are
```

- Wonderful, first working version of noise -> light display! Very pleased. 
    - Soldering works, wiring works, code works.
    - And I understand (more or less) what's going on, chat's in Super Teacher Mode, so isn't just feeding me code. 

- Time to start a new repo
    - TBD: these working-notes are in the embedded-playground repo
    - semi-solved, copied to noisy-display repo, this is now the main file

### eod
- Oh very satisfactory. Basic thing works 
- created new repo embedded/noisy-display
- split off microphone and noise_display
- tried to mess with config.h but things got confused, so that still needs sorting out

```
# Future steps
1. Improve the measurement/display behaviour. Play with the working device and decide what feels right. We already have hysteresis; perhaps add fast-rise/slow-fall behaviour if the LEDs are too twitchy. More importantly, decide what “persistent noise” means. A quarter-second measurement is good input, but a café warning probably shouldn’t turn red because somebody drops a glass.
1. Do the real-world alley experiment. On an evening when there’s useful noise, put the microphone somewhere sensible and record what you hear versus what it measures: quiet alley, ordinary café conversation, intrusive noise, very loud noise. That’s when we establish useful thresholds. We can also compare its estimated SPL with a phone sound-meter app as a rough sanity check. Proper calibration can come later.
1. Then revisit the signal processing. At that point we’ll know whether the estimated SPL conversion is good enough and whether we want proper calibration and perhaps A-weighting. A-weighting is especially relevant to environmental noise because it approximates the frequency sensitivity of human hearing. This is also where I’d probably separate the current microphone responsibility into acquisition versus sound-level processing—but only once there’s enough code to justify it.
1. Make it autonomous. Get rid of its dependence on the Mac/Serial Monitor. Give it sensible startup behaviour, perhaps use the onboard LED as heartbeat/error indication, power it from a standalone USB supply, and have it sit there happily doing sound → lights indefinitely. That’s quite an important embedded milestone: the computer is no longer part of the device.
```

## 20260918
- right, Herman's fiddling around with the breadboard, what am I doing today?
- start looking at the persistent noise problem

### eod
- setting up first set of unit tests to test the signal processing part
- working well

### next time
- continue messing around with hysteresis
- move main test code into assert_xxx()
- and continue

## 20260919
- nice got a whole day to fool around
- move code around
- figure out the boundaries yourself, set up a few more tests
- continue

### notes
- oled 
```
OLED signal   ESP32-S3       Purpose        (wire)
---------------------------------------------
VCC           3V3            power          red
GND           GND            ground         blue
DIN           GPIO 11        SPI MOSI/data  orange
CLK           GPIO 12        SPI clock      green
CS            GPIO 10        chip select    grey 
DC            GPIO 9         data/command   yellow
RST           GPIO 8         reset          purple
```
## 20260920
- No coding today, but we did a street ('field') test last night:
    - Hacked together a baffle box from the spongy part of a couple of dishwasher sponges. Seem to work fairly well
    - It was pretty noisy last night.
    - Subjectively the lights seem to react well to the diff sounds. And the levels more or less corresponded to our subjective feelings.
    - The lights are now [greenx2 amberx3 redx3].
    - min-db: 55 max-db: 85

 - One thing we noticed is that it very rarely fell much below 4 lights (2 amber). Which is prob correct, as it was noisy. But it led us to thinking that a way to dial in some 'sensitivity' may be useful. 

 - Best implementation is prob to use the oled KEY0 button to cycle through "sensitivities": low, medium, high, [chat noisydisp 1230]. eg define them as

```
LOW sensitivity       65 ───────── 90
MED sensitivity       60 ───────── 85
HIGH sensitivity      55 ───────── 80
                      0             8 lights
```

- Alternatively: "There is another possibility worth keeping in mind: perhaps you don’t actually want three sensitivities. You might instead want one configurable baseline—“below this level, don’t light much”—while leaving the upper/red threshold fixed. That may correspond more closely to the real question: when does ordinary background street noise become noise worth drawing attention to? Your next couple of street tests can tell us which interpretation feels useful."

- Successful test!

### notes
- ah well managed to squeeze a bit it. 
- connected KEY1 of the oled to the esp
    - ha but don't use gpio 19 or 20 as they are the built-in usb pins
- reading the button is the same as the small experiment that I did to read the onboard button (see chat 20260910 1830). There's nothing special about it being on the oled. 
- next time implement
    - reading the button
    - debouncing the input (properly using 2 vars)
    ```
    int raw_state = digitalRead(BOOT_BUTTON_PIN);

    if (raw_state != last_raw_button_state) {
        last_change_time = now;
        last_raw_button_state = raw_state;
    }

    if (now - last_change_time >= DEBOUNCE_MS) {

        if (raw_state != stable_button_state) {
            stable_button_state = raw_state;

            if (stable_button_state == LOW) {
                colour_index = (colour_index + 1) % 3;
                show_colour();
            }
        }
    }    
    ```    

### eod
- button connected and being read
    - without debouncing the button seems to react quicker
    - with debouncing it sometimes seems to miss it, or you have to press and hold 
    - but it works!

### next time
- figure out whether debouncing is useful or not, or figure out how to tune it
- then implement sensitity, cycling and display on the oled

- but make beads first and do some of the other stuff

## 20260921
- beads made. house-howto started
- oh, go do a bit of shopping
- so a few hours to fool around. 
- try get the button working? 

### notes
- ah, okay, debouncing works well, but the microphone is hogging the cycles.
- so need to read in smaller chunks, and process only when the array is full

### eod 
- okay, chunked buffer is working and now the button press is very reactive
- sensitivy enum is set up
- key1 is hooked up and clicking it cycles through the sensitivites (and displays it as well)
- had to fiddle witht eh display, but have also parameterised it a bit, so it makes it easier to change
- next part is deciding what the values mean and how to implement it

### next time
- implement sensitivity ranges


## 20260922
- slowly should be turning my mind to other things. 
- Need to setup TravelCat. That will prob take a few days (esp email client)
- so today, try the sensitivity implementation which changes the lower bound. 

### eod
- sensitivity is implemented. Turned out to be fairly simple. Now waiting for more field tests
- decided to dabble around with wifi in noisy-display/src/experiments
    - wifi_test: basic wifi connection
    - wifi_scanner: scan for all wifi networks
    - wifi_events: wifi connection using wifi events
    - web_server: tiny web-server, serving root (/) and /uptime

- sends json response (application/json) instead of text/plain
    - first manually assembled
    - then using JsonDocument (need lib_deps = bblanchon/ArduinoJson )
- served at /api/status

### next time
- if enough time (should be) try to add web-server to noisy-display
- hmm, ordered extra esp. Prob set that up instead (for wokwi etc too)

## 20260924
- few hours to fool around. still waiting on 2nd esp.
- do a few more wifi experiments
    - send back dynamic data
    - fool around with hotspot on/off
    - accept http input eg GET /api/hello?name=Jennie. Return {"message":"Hello Jennie"}

### eod
- okay those basic tests work
- started trying to get wokwi working as well. split secrets into config, with build flag in PIO.ini. But seem to have lost serial output? 

## 20260925
- new dev board has arrived! It's an official one in an official box. 
- https://documentation.espressif.com/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.1.html
- got into a mess yesterday, but learnt today 
    - diff betw [env:xxx] and [xxx]
    - the former defines a buildable PIO environment
    - the latter is a named section
- So it's better to mostly use sections. But realise that overlapping properties can be a problem, so split the responsibility something like:

```
esp_base       → platform/framework/common serial config
board_n32r16v  → flash/PSRAM/hardware
web_server     → source files + ArduinoJson dependency
wifi_home      → network-selection define
```

### notes
- okay the boards have names now:
    - wren: is the original board, hooked up to noisy-display
    - swift: is the new board, available for experiments
- poss to hook up both to crazycat, makes use of platformio-local.ini (must be specified in the [platformio] section!) to define the ports

- clues on how to define neopixel colours: https://forums.adafruit.com/viewtopic.php?t=80363
```
• Red: strip.Color(255, 0, 0) or 0xFF0000
• Green: strip.Color(0, 255, 0) or 0x00FF00
• Blue: strip.Color(0, 0, 255) or 0x0000FF
• Yellow: strip.Color(255, 255, 0) or 0xFFFF00
• Cyan: strip.Color(0, 255, 255) or 0x00FFFF
• Purple: strip.Color(255, 0, 255) or 0xFF00FF
• White: strip.Color(255, 255, 0) or 0xFFFFFF
• Off (Black): strip.Color(0, 0, 0) or 0x000000
```

### eod
- wren is now running noisy-display again
- can send swift web-server a POST request to turn the onboard led on/off
```curl -X POST "http://192.168.2.48/api/led?state=on"```
- add naughtily ordered yet more breadboards (from eleshop)


### next time 
- run web-server on wren, see if swift can request /api/status

## 20260927
- asked chat to suggest some travel experiments
```
Yes. Given Swift + Mac + USB cable only, I’d make the trip mostly about the ESP itself and networking/software rather than peripherals. You can get surprisingly far without attaching a single component.

And since you’ll have Wokwi as well, there’s a nice division: learn/test generic ideas in Wokwi; use Swift when the real hardware or real network matters.

Here are the experiments I’d put on the menu, roughly from small/easy to increasingly interesting.

1. Finish the HTTP server properly. You’re already most of the way there. Add GET /api/status, a POST that changes some internal state, sensible 404 responses, query parameters, and HTTP status codes such as 200/400/404. You could make /api/status report useful real information:

{
  "name": "swift",
  "uptime_ms": 123456,
  "wifi": {
    "ssid": "hotel-wifi",
    "rssi": -57,
    "ip": "192.168.1.42"
  },
  "heap": {
    "free": 342112
  }
}

That would teach you quite a lot about designing a tiny API without becoming a project.

2. Make Swift an HTTP client. So far you’ve mostly done:

Mac ──HTTP──> Swift

Turn it around:

Swift ──HTTP──> server

Use HTTPClient to GET a simple public endpoint and inspect the status code, headers and body. Then try JSON and parse the response with ArduinoJson. That introduces a pattern you’ll almost certainly want later.

3. Run both client and server. Swift can happily be both:

                 GET /api/status
Mac ─────────────────────────────> Swift
                                     │
                                     │ GET something
                                     ▼
                                  Internet

This starts making the ESP feel less like an Arduino with Wi-Fi glued on and more like a small networked computer.

4. Explore Wi-Fi failure properly. You’ve already started this and it’s particularly suitable while travelling because you’ll encounter different networks anyway. Experiment with connection timeout, disconnect events, reconnect, wrong credentials, network disappearing, network returning, and perhaps falling back from one known SSID to another.

You could give Swift a little connection state machine:

DISCONNECTED
     ↓
CONNECTING
     ↓
CONNECTED
     ↓
LOST
     ↓
RECONNECTING

Don’t necessarily build an elaborate framework around it; just observe and understand the behaviour.

5. Multiple known networks. This follows naturally from your home/phone/Wokwi configuration work. Instead of compiling Swift for one network:

HOME
PHONE
WOKWI

let the firmware know several networks and choose one that’s available. That begins answering the earlier question of what a real NoisyDisplay should do when moved somewhere else.

6. Wi-Fi scanning. Very small and quite fun:

Swift scans
   ↓
HotelWifi       -42 dBm
JenniesPhone    -61 dBm
SomebodyElse    -78 dBm
...

Then experiment with RSSI. Walk Swift around the room and see what happens to signal strength.

That also gives you some real numbers behind the vague Wi-Fi-bars concept.

7. Try mDNS. Instead of remembering:

192.168.1.42

try reaching:

swift.local

That’s a particularly useful little experiment for NoisyDisplay because DHCP addresses change. A human-friendly device name is much nicer than hunting for its IP address.

8. Give Swift a tiny web page. You’ve been returning text and JSON. Return HTML instead:

Swift
Uptime: 3h 42m
Wi-Fi: connected
RSSI: -53 dBm
Free heap: 351 KB

Don’t turn this into frontend development. 😄 Just hand-write perhaps 15 lines of HTML and serve them.

Then perhaps have that page use JavaScript to fetch /api/status. Suddenly you’ve got:

browser
   │
   ├── GET /
   │       ↓
   │      HTML
   │
   └── GET /api/status
           ↓
          JSON

That’s directly relevant to the eventual idea of giving NoisyDisplay — and even MigTool, conceptually — a simple web interface.

9. Server-Sent Events or polling. Once the status page exists, make it update automatically. Start with JavaScript polling:

every 2 sec
    ↓
GET /api/status
    ↓
update page

That’s very easy and teaches the principle. Later you can investigate pushing updates from ESP → browser.

10. Explore non-volatile storage. Swift has plenty of flash. Learn ESP32 Preferences/NVS:

preferences.putString("name", "Swift");

Reboot:

preferences.getString("name");

Then use the web API to change a value, reboot Swift, and discover that it’s still there.

That’s a useful milestone:

POST setting
     ↓
store in NVS
     ↓
power off
     ↓
power on
     ↓
setting survives

Now you’re starting to have an actual configurable appliance.

11. Wi-Fi configuration portal. This is a bigger experiment, but very relevant eventually. If Swift can’t connect to a known Wi-Fi network:

No known Wi-Fi
      ↓
Swift creates its own access point
      ↓
Mac connects to Swift
      ↓
configuration page
      ↓
enter SSID/password
      ↓
Swift stores credentials
      ↓
restart/connect

I wouldn’t start there. But several of the earlier experiments—web server, NVS, scanning, connection state—lead naturally towards it.

12. OTA firmware update. Another very useful ESP trick: upload new firmware over Wi-Fi rather than USB.

That’s probably towards the end of the holiday menu, because you want to understand what you’re doing before deliberately teaching Swift to rewrite its own firmware. But it’s a nice goal:

pio run -t upload
        │
       Wi-Fi
        │
        ▼
      Swift

No USB upload cable required except for recovery.

And there are a few hardware-free ESP experiments that aren’t networking at all: timers, FreeRTOS tasks, queues, watchdog behaviour, PSRAM allocation, measuring heap fragmentation, deep sleep/wakeup timers, and examining what survives different kinds of reset. Those are useful, but I wouldn’t rush into FreeRTOS just because it’s there.

What I’d actually take with me

I’d resist packing a travelling electronics laboratory. Your proposed kit sounds just right:

Swift
USB cable
travel Mac
breadboard purely as physical protection

You don’t even really need the breadboard electrically.

Swift itself already gives you:

Wi-Fi
Bluetooth
RGB LED
32 MB flash
16 MB PSRAM
timers
NVS
USB/UART
two CPU cores

That’s an enormous playground without a jumper wire in sight.

A nice loose progression

If you feel like programming while away, I’d roughly wander through:

HTTP server          ← you're here
     ↓
POST + state changes
     ↓
better /api/status
     ↓
mDNS (swift.local)
     ↓
tiny HTML status page
     ↓
page fetches JSON
     ↓
HTTP client
     ↓
Wi-Fi scanning/reconnection
     ↓
NVS/preferences
     ↓
configuration survives reboot
     ↓
perhaps configuration portal

None of those needs to become part of NoisyDisplay. Keep experiments/ exactly for this purpose. If you get bored halfway through one, abandon it.

And I’d definitely keep Wokwi Wi-Fi as a separate unfinished problem, rather than making it a prerequisite. Swift is now known-good, portable between both Macs, and can connect to real Wi-Fi. You don’t need to spend your holiday debugging a simulator in order to learn ESP networking.
```

## 20260928
- installing docs on travelcat (see embedded/offline-docs)
- $ brew install ripgrep

```
cd offline-docs/
rg "onNotFound" arduino-esp32/
rg "HTTPClient" arduino-esp32/libraries/
rg "Preferences" arduino-esp32/libraries/

rg "class WebServer" ~/.platformio/packages/framework-arduinoespressif32/

# case-insensitive
rg -i "webserver"

# only C++ headers
rg "HTTPClient" -g "*.h"

# line numbers are normally shown automatically
rg "onNotFound" arduino-esp32/

# list matching filenames rather than matching text
rg -l "Preferences" arduino-esp32/
```

## 20260930
- got wokwi serial sorted out, it needs usb_native for the serial monitor

## 20261006
- flight to bangkok cancelled, hanging around until Thurs, so a bit of time to play with this

### notes
- wokwi web server
    - wokwi.toml (wokwi-build) 
    ```
    [[net.forward]]
    from = "localhost:8180"
    to = "target:80"
    ```
    - connect to Wokwi-GUEST
    - THEN, http://localhost:8180/api/status

- C types are a zoo, for embedded: [noisydisplay 17/9 11:40]
```
INTEGER       FLOATING POINT

int32_t       float
int64_t       double
uint32_t      long double
uint64_t
```

- verbose build: $ pio run -e web_client_swift -v

### eod
- baby web server now handles 404 and 400
- rudimentary web client working on wokwi and swift,
    - makes 2 hard-coded requests 
    - uses json deserialize
    - and dabbles with WiFiClientSecure
- So that's parts 1 and 2 of the Holiday List

### next time
- combine the web server and client together. (part 3)

## 20261123
- Tentatively poking around at the edges. Need to get NoisyDisplay back from Tana
- Anyway, have installed postman extension so at least there's a primitive doc of the little mini-webserver's api. Plus it can generate the curl command. 
    - Decided to combine led_on and led_off requests into led_state, and have to select the on/off state. Still a bit clumsy

### next time
- Start new experiment web_clientserver.cpp
- And there's something a bit funky about setting/reading the led-state?
    - ah no, the "pretty" output of the postman extension doesn't update properly, use raw

## 20261125
- ah, after restart, swift has a diff ip address, so maybe solve mDNS first
- also note that after plugging up (no upload) that the connection is never (re)made, so therefore the state machine is necessary!

### notes
- mDNS
    - multicast DNS
    - https://randomnerdtutorials.com/esp32-mdns-arduino/
- in postman, rather than changing baseURL each time, use 3 diff environments (IP4, mDNS and wokwi, latter doesn't work yet)

## 20261126
- finished yesterday without updating notes, and started today without ditto
- but I've finally started messing around semi-seriously
- have split off wifi-connection and mdns-connection
- still need to figure out how to test it properly, but it's good to mess around again

### tbds
- simple web page experiments, also with javascript

## 3. Experiment A — serve static HTML

First, no JavaScript whatsoever.

In your C++ program, define a simple HTML page:

```
const char* index_html = R"HTML(
<!DOCTYPE html>
<html>
<head>
    <title>Swift</title>
</head>
<body>
    <h1>Swift Status</h1>
    <p>Hello from Swift!</p>
</body>
</html>
)HTML";
```

A little bonus C++ learning here: `R"HTML(...)HTML"` is a raw string literal. It allows you to include multiline text and quotation marks without escaping them. `HTML` is simply a delimiter we've chosen.

Then register another route alongside your existing `/api/status` route:

```
server.on("/", HTTP_GET, []() {
    server.send(200, "text/html", index_html);
});
```

Navigate to `http://swift.local/` in your browser.

That's experiment A done.

## 4. Experiment B — a little JavaScript

Before doing any networking with JavaScript, I'd experiment with manipulating the HTML page itself.

Replace your HTML body with:

```
<body>
    <h1>Swift Status</h1>

    <p id="status">Waiting...</p>

    <script>
        const element = document.getElementById("status");
        element.textContent = "Hello from JavaScript!";
    </script>
</body>
```

There are three concepts here:

- `document` represents the HTML document loaded by the browser.
- `getElementById()` finds a particular HTML element.
- `textContent` allows you to change its textual content.

The browser initially constructs the page from the HTML, then executes the script and changes the paragraph.

This is called DOM manipulation (Document Object Model).

You can even experiment with these commands directly in your browser's developer console without rebuilding Swift every time.

## 5. Experiment C — fetching the API

Now we get to the interesting bit.

JavaScript has a built-in function called `fetch()`, which is roughly analogous to your use of `HTTPClient` on Swift.

I'd initially try this in the browser's developer console while viewing your Swift page:

```
const response = await fetch("/api/status");
```

Then:

```
console.log(response.status);
```

And:

```
const data = await response.json();
console.log(data);
```

Let's look at those operations individually.

| JavaScript             | What it does                                                                         |
| ---------------------- | ------------------------------------------------------------------------------------ |
| `fetch("/api/status")` | Makes an HTTP GET request                                                            |
| `await`                | Waits for an asynchronous operation to complete within the current execution context |
| `response.status`      | Returns the HTTP status code                                                         |
| `response.json()`      | Reads and parses the JSON response                                                   |
| `console.log()`        | Displays information in the developer console                                        |

Notice that we're using a relative URL:

```
fetch("/api/status")
```

There's no IP address or `swift.local` hardcoded into the JavaScript. The browser automatically uses the same origin that served the page.

Consequently, this should also work when you serve the page from Wokwi via `localhost:8180`.

And because both requests are to the same origin, you don't need to worry about CORS for this experiment.

## 6. Experiment D — putting it together

Once you've understood the individual commands, you can put them inside your HTML script:

```
<script>
    async function updateStatus() {
        const response = await fetch("/api/status");
        const data = await response.json();

        document.getElementById("status").textContent =
            JSON.stringify(data);
    }

    updateStatus();
</script>
```

Two new things:

`async` declares a function that can use `await` and returns a Promise.

`JSON.stringify()` converts a JavaScript object back into a JSON string so we can display it as text.

Here's an interactive mock-up of what you're aiming for, using illustrative JSON rather than your actual API response.

[http://swift.local/](http://swift.local/?utm_source=chatgpt.com)

Demonstration only — not connected to your ESP32.

It's deliberately crude. Later you can extract individual properties from the JSON object, display them in separate HTML elements, and make the page look nicer.

## 7. Where this can go next

Once you've got that working, there are some natural extensions:

- Add a button to refresh the status.
- Automatically refresh the status using `setInterval()`.
- Handle HTTP errors and failed connections using `try` and `catch`.
- Move the HTML into a separate file, eventually exploring LittleFS.
- Combine Swift's HTTP client and server functionality.

But I'd leave all of those for later.

For now, I'd particularly like you to experiment with JavaScript in the browser developer console. Given your programming background, the syntax shouldn't be particularly challenging. The unfamiliar bits will probably be the DOM, asynchronous execution and the browser's networking APIs.

Start with experiment A and B. Then we can work through `fetch()`, Promises and `async`/`await` in a bit more detail. Those are worth properly understanding, rather than just copying working JavaScript.

### eod
- started fooling around with more parameterisable status page
- but replace tedious String + with a template and replace(). this is a good experiment for now, though perhaps replace with a buffer later? or get javascript to do the replacement? 

### next time
- use a template for the index page
- continue with html/javascript experiment, don't forget to use the dev console for JS.

## 20261127
- okay, let's see how far we get today. start with the template

### eod
well that was quite satisfying, did the following:
- replaced the stupid string concats with templates, used replace() to change placeholders (bit obsolete now)
- wrote some javascript (!) to fetch the api/status and output the data to a css-styled table
- page auto-updates every 5 secs 

- tried to get wokwi working but it seemed pretty flakey and wouldn't auto-update, so abandon it again. 

### next time
- set up tests for wifi, with chat's help, see test-matrices.md
- set up proper state machine?
- separate html from the code, what about littlefs? hmm, sounds complicated...
- still have to merge client to server. but I'm not really sure why
- ah, add a call to the openweather api and display the current weather, last retrieval time and api status on the board status page. useful for house monitoring later too.
- oh, the led status is currently displayed on the page, but maybe I should turn it into a switch (checkbox)

## 20261128
- try changing the LED from the status page, in theory everything is in place except for the UI

### eod (very short day)
- okay led on/off not working yet, but UI is in place. coupla things:
    - state is not being passed as the arg? to the POST?
    - and even if it was it wouldn't work properly because the server expects a on/off string and it's being passed as a bool, something has to change

### next time
- finish the led 
- look into open weather (in sep file), start with a openweather_client.cpp

## 20261130
- started ferreting around trying to understand the led problem
- seems like I'm confusing 2 concepts, send params as form params (what I'm used to) and sending them as json 
- fix to do the latter
- (then openweather, feels like messing around, but will need it at some point)
- maybe try and sort out the mdns slowness and the wokwi mess too

### eod
- wokwi sorted out for the board status. think it was a rebuild problem
- okay, LED sorted out for swift, but not for wokwi. Tried gpio 38 and 48 but abandoned as not important for now
- got a basic openweather_client working. 
    - lat/lon are hardcoded (and should be looked up?)
    - building the string is really shoddy, do it the c++ way
    - current_weather() should return the whole response json, the caller decides what to do with it

### next time
- fix current_weather(), see above
- then make ow-client a module i/of standalone prog (or at least extract the code)
- and add it to the board-status page, together with the weather icon

## 20261201
- fiddling around with current_weather
    - now using snprintf() to format the url
    - have figured out how to extract the data
    - using wokwi for testing (works well)
- problems
    - request blocks
    - when/how to do the first request (at startup)

### eod
- starting to run out of puff
- have solved first request bug for webpage (javascript) (and openweather-client)
- mini test of creating a "hello" freertos task
- next is to call http.get() from the weather task

### next time
- continue working on the weather task
- then need to figure out how to share the weather data (mutex and queues)

## 20261202
- okay, where are we? 
    - wokwi works so can use that for quick tests
    - starting to sort out c++ strings (a bit)
    - can retrieve the weather, but http.GET() blocks
    - so started working on making a freertos task, FRTS is being used by the esp anyway
    - but that brings in other problems like how to share the weather data?

- get weather task working with just the heartbeat
- add { "meta": { "last_retrieved": timestamp}}
    - ah, would also need to set the esp clock with NTP (?) and configTime(), see https://randomnerdtutorials.com/esp32-date-time-ntp-client-server-arduino/
- share weather data (make it sharable)

### notes
- weather task now works, seems to be also fine with timeouts etc
- but it's about time to get some testing organised
- tbd: html page should be separated out for the status page.

### eod
- test_integration/ seems to work for wokwi and ip4. chat-written tests
- started working on mutex. I understand how to take and release the mutex, but I'm not sure how and where to declare the shared struct. but too tired to figure it out at the moment. maybe go and prep dinner first. 
- okay, mutex and setting up of the data is improved

### next time
- add set_current_weather()    Publish shared data safely
- get_current_weather()    Retrieve a safe snapshot

## 20261203
- ah, static in c++, if defined outside of class or function then it is private to that compilation unit (and therefore only one of them)
- okay, figure out what I did yesterday
- add access to the shared data
- add retrieved_timestamp to openweather data
- default values for retrieved OW data
- then?

### notes
- ah, best to declare "everything" static in a c++ module, unless it's part of the public interface. 

### workflow
- [x] Extract the OpenWeather module
- [x] Adapt the standalone OW-client experiment
- [] Verify that retrieval, heartbeat and failure handling still work
- [x] Implement initial data availability 
- [x] Implement retrieval metadata (time last retrieved)
- [x] Incorporate weather into /api/status
- [x] Run the existing Python regression suite
- [x] Extend the Python tests to cover weather data
- [x] **Change retrieval interval for openweather!**
- [x] Add weather fields to the HTML status page
- [] Test web server responsiveness during a slow weather request
- [x] Separate the html page

### eod
- okay, pretty good, I understand a bit more about c++, mutexes and esp time
- weather data is now part of the api/status results
- Started adding fields to status page
- increased weather time to 10mins, but last-retrieval time is confusing?

### next time
- change openweather time interval!!

## 20261204
- Work on status page: 
    - separate the html/javascript
    - make it look prettier
    - get and display icon

### workflow
- [x] Handle unknown weather retrieval timestamps in JavaScript
- [x] Experiment with LittleFS on Swift
- [x] Serve a minimal standalone HTML file
- [x] Verify filesystem support in Wokwi
- [x] Extract the existing HTML, JavaScript and CSS
- [x] Run the integration tests again
- [] Experiment with CSS and dashboard layouts    

### LittleFS
- https://randomnerdtutorials.com/esp32-vs-code-platformio-littlefs/
- grunt: 
    - [x] Examine the supplied partition CSV files.
        - cat ~/.platformio/packages/framework-arduinoespressif32/tools/partitions/default_16MB.csv
    - [x] Configure Swift's partition table explicitly. Use modem_port!
    - [x] Upload the firmware and LittleFS image again.
    - [x] Verify file reading and filesystem capacity on Swift.
    - [v] Experiment with [writing and] reading a file on Swift.
    - [x] Get merged firmware working in Wokwi.
        - https://docs.wokwi.com/vscode/platformio?utm_source=chatgpt.com
    - [x] Include the LittleFS image in the merged firmware.
    - [x] Return to the web server experiment.

### notes 
- littleFS and wokwi after /data/ has changed
    - clean, build FS, upload FS, build image, run wokwi

### eod
- littlefs installed and mostly working
    - odd glitch that wokwi doesn't recognise file being renamed from styles.css to style.css [fixed itself]
    - it works on swift, but may need to come back to this [no need?]
- index.html can now be served statically by the webserver, together with the javascript and css (as minimal as it is)

### next time
- need to tidy up the web_server handling 
- look at typescript checks, just gives me lots of red lines
- what is API status meant to be?
- don't forget the weather icon
- then finally fiddle around with css

## 20261205
- let's start with tidying up status_page, then get the weather icon
- oh don't forget https

### notes
- ah, neat trick. Now that littleFS works I can serve the data/ files directly without involving swift or wokwi (which are both slow updating the FS)
```
$ cd ~/dev/embedded/noisy-display
$ python3 -m http.server 8000 --directory data
### then browse to localhost:8000
```

### eod
- getting too tired to think properly
- status_page no longer needed as the html etc files are now in /data
- basic css is sortof working, it doesn't feel natural yet
- fiddling around a bit more with javascript, getting a bit used to it, css is still a bit of a mystery
- layout looks better on phone 

### next time
- work on improving the css 
- check integration tests still work   
- look at typescript checks, just gives me lots of red lines
- https!!!

- after that? time to implement the webserver on noisy?

## 20261207
- let's learn (enough about) figma
    - https://help.figma.com/hc/en-us/sections/30880632542743
- design board status page
- design css, according to cube? (check with chat)


- uptime display seems off if > 24 hours?
- cubecss seems interesting
    - https://www.youtube.com/watch?v=NanhQvnvbR8
- and maybe time to get a few rudimentary figma skills

### notes

| Component  | Responsible for  | Not responsible for  |
| -----------| ---------------- | -------------------- |
| Page       | Overall width and margins            | Card appearance           |
| Dashboard  | Arrangement of cards                 | Card contents             |
| Card       | Border, background, internal padding | Position within dashboard |
| Data row   | Arrangement of label and value       | Card appearance           |
| Status indicator | Presentation of a state        | Determining the state     |
| Button     | Appearance and interaction feedback  | Position on page          |

- css is getting a bit messy, chat has some ideas

### workflow
- [x] Remove the old table, duplicate IDs and commented-out experiments.
- [x] Move the header outside the dashboard grid.
- [x] Correct the design tokens.
- [x] Get the weather layout working as intended.
- [x] Experiment with .stack and .spread as independent compositions.
- [x] Get status working
- [x] Separate component appearance from layout responsibilities.
- [x] Test at several browser widths.

### next time
- fix up css, see above 

## 20261208
- quite a bit of theory yesterday, not sure how much I absorbed, but I'll keep fiddling with the css today. 

### eod
- okay that's looking a lot better, the html/css/js are much saner
- starting to understand cube, seems to be quite useful and feels maintainable
- css is such a huge language!
- anyway starting to get to the end of the webserver experiment, still to do:
    - [x] Rerun the existing integration tests on Swift and Wokwi.
    - [x] Update the tests where the API contract has changed.
    - [x] Add tests for serving the LittleFS resources (HTML, CSS, JS).
    - [x] Test the dashboard at different browser widths.
    - [x] Commit and possibly tag this working version.

### next time
- consolidate current experiment
- test edge cases: mock weather server?

### new experiments
- add aht20 to swift, and if detected add climate panel to dashboard
- multiple known wifi networks
- https
- esp-now?

## 20261209
- get chat to summarise my next workflow
- ditto to write new tests
- discuss test edge cases: mock server?
- vertical spacing is too large, how to fix??
- mobile layout is not very compact
- move current experiment to its own sources? BoardStatus?
- split off css reset to sep file?


### workflow
#### A. Finish dashboard styling
- [x] Investigate vertical spacing using DevTools
- [x] Adjust compact mobile layout
- [x] Extract reset.css
- [x] Check desktop and phone layouts
- [x] Remove remaining obsolete CSS

#### B. Regression testing
- [x] Rebuild firmware and LittleFS images
- [-] Rerun existing integration tests on Wokwi
- [x] Rerun existing integration tests on Swift
- [x] Fix any regressions

#### C. Extend current integration tests
- [x] Test HTML, CSS, reset.css and JS resources
- [x] Test resource content types
- [x] Test missing resources (404)
- [x] Check current /api/status JSON contract
- [x] Verify weather availability and nullable fields
- [x] Review LED command validation tests
- [x] Test repeated status requests and basic responsiveness

#### D. Optional AHT20 climate monitoring
- [x] Reuse existing AHT20 sensor code
- [x] Detect sensor during initialisation
- [x] Define climate data structure and availability semantics
- [x] Implement periodic climate retrieval
- [x] Extend /api/status
- [x] Add optional climate dashboard card
- [x] Test with and without AHT20
- [x] Add climate integration tests

#### E. Consolidate
- [x] Run full integration test suite again
- [x] Update brief technical documentation
- [x] Commit working version

## Backlog 

See backlog.md

|   | Area         | Future experiment                                 |
| --| ------------ | ------------------------------------------------- |
| ✅| Architecture | Extract BoardStatus into a standalone application |
|   | Architecture | Colocate .cpp and .h files?                       |
|   | Testing      | Mock weather server                               |
|   | Testing      | Failure injection and recovery                    |
|   | Testing      | Long-running stability and heap monitoring        |
|   | Networking   | Multiple known Wi-Fi networks                     |
| ✅| Networking   | HTTPS client with certificate validation          |
|   | Networking   | HTTPS server                                      |
|   | Networking   | ESP-NOW communication                             |
|   | Security     | Authentication and authorisation                  |
|   | Security     | Request limits and defensive validation           |
|   | Security     | Network isolation and VPN access                  |
|   | Hardware     | Sensor rediscovery and recovery                   |
|   | Deployment   | Firmware and LittleFS update workflow             |
|   | NoisyDisplay | Integrate reusable networking and status services |
|   | WiFi         | Boot with the access point unavailable.           |
|   | WiFi         | Access point becomes available after boot.        |
|   | WiFi         | Connection lost during normal operation.          |
|   | WiFi         | Automatic reconnection.                           |
|   | WiFi         | Repeated connection losses.                       |
|   | WiFi         | Web server and mDNS availability after reconnection.|           
|   | WiFi         | Continued sensor measurements while disconnected. |      
|   | Weather      | Display windspeed (beaufort) and direction (icon?)|      

### eod

- new integration tests added for web-resources and responsiveness
- extracted css reset to reset.css
- wokwi testing is a bit iffy now, doensn't seem to update FS properly and now with aht20...
- renamed -- in platformio.ini only -- web_server to board_status
- started implementing aht20
    - wired correctly
    - configured reasonably (but could be more elegant?)
    - startup and sensor reading working
    - but doing something weird with the results, as I keep overwriting them (too tired to figure it out now)
    
### next time
- fix the climate aht20 problems, stop overwriting latest results 
- implement frontend for climate
- continue with workflow

## 20261210
- gotta get my flu shot first but after that...
- fix climate update bug
- implement frontend

### notes
- making progress. climate bug fixed, frontend works 
- some tidying up climate.cpp
    - [x] Fix the sensor string comparison.
    - [x] Make the first retrieval immediate.
    - [x] Separate retrieval attempts from successful readings.
    - [x] Preserve the previous reading on failure.
    - [x] Separate update_climate() from get_current_climate().
    - [x] Clarify the meaning of available in the JSON response.
    - [x] Add climate integration tests.


### eod
- too tired to continue
- climate panel looks good and is only shown when climate data is available (quite cool)
- sorted out the climate bug, made it more like weather. separate update from retrieval
- have chat-generated test_climate.py and docs (boardstatus.md)
- have tagged this version as both noisy-0.1.0 and boardstatus-0.1.1
- next time start a new branch and set up board status

### next time
- START A NEW BRANCH
- copy web_server.cpp to boardstatus.cpp
- extract web-server stuff (just generic web server stuff, not api specific?)

## 20261214
- Okay, so I did have a cold, and hung around bed for 3 days. Luckily it was a good stopping point and totally diff situation to the last cold/flu. 
- Realised that openweather was being called too often 
- Although branch already started, no commits yet, so switch back to main

### notes
- board-status extraction
```
The distinction I'd make is:
- boardstatus.cpp — application orchestration, configuration, setup() and loop().
- web_server.cpp — reusable HTTP server functionality, if and when you extract that responsibility into a separate module.
```


| Responsibility                       | Belongs in             |
| ------------------------------------ | ---------------------- |
| Mounting LittleFS                    | Generic infrastructure |
| Registering application endpoints    | BoardStatus            |
| Serving static resources             | Generic web server     |
| Default not-found handling           | Generic web server     |
| Starting the server                  | Generic web server     |
| Handling incoming requests           | Generic web server     |
| Implementing status and LED handlers | BoardStatus            |

- Extraction complete and merged back to main
- Another side, but very useful experiment, is to fool around with data logging, using the aht20, probably need a new workflow....

- grunt, fair bit of work, maybe something a bit more digestible to start again. 
- add extra diagnostics first
```
    "memory": {
        "flash_bytes": 33554432,
        "heap_free_bytes": 210432,
        "heap_min_free_bytes": 185216,
        "heap_largest_free_block_bytes": 163840,
        "psram_total_bytes": 16777216,
        "psram_free_bytes": 16515072
    }
}
```

### eod
- not bad for a nothing-sorta day
- extracted boardstatus into its own app
- added extra memory stats to boardstatus
- now using https for openweather client, was fairly painless
- figured out how to colocate .h and .cpp files, only for openweather at the moment. Do it bit by bit

### what to do about noisy? 
- demo has been postponed yet again, probably until next month
- possible workflow
    - [] Integrating the reusable networking and web server modules.
    - [] Exposing current noise measurements through a status API.
    - [] Developing the data logging infrastructure.
    - [] Making noise thresholds configurable.
    - [] Improving diagnostics and unattended operation.
    - [] Experimenting with ESP-NOW for a separate sensor and display.

```
Week	Focus
1	BoardStatus diagnostics, circular buffer and AHT20 logging
2	HTTPS client and Wi-Fi resilience
3	ESP-NOW experiments using Swift and, if needed, another development board
4	Begin integrating proven services into NoisyDisplay
```

### next time
- start looking at logging/saving the aht20 data
- implement a circular buffer, ugh templates...

## 20261215
- Okay let's tackle the circ buffer. chat is encouraging me:
    - implement it as simply as poss first, without template, just ints to start with
    - has given me the .h, I have to figure out the implementation
    - we're going to do it TDD, 

### Circular Buffer
#### Contract

| Operation                  | Behaviour                          |
| -------------------------- | ---------------------------------- |
| `push(value)`              | Append a new value                 |
| `push()` when full         | Overwrite the oldest value         |
| `get(0, value)`            | Retrieve the oldest retained value |
| `get(size() - 1, value)`   | Retrieve the newest value          |
| `get()` with invalid index | Return false                       |
| `size()`                   | Number of retained values          |
| `capacity()`               | Maximum number of values           |
| `clear()`                  | Reset to an empty state            |

Reading a value does not remove it. That's an important distinction from a conventional FIFO queue.


### notes
- c++ overloading of const, yet again: This declaration
```std::size_t size() const; ``` 
says that the size() function will not change any of the data members of the class.

- unity testing
```$ pio test -e native -f test_circular_buffer```

- Okay, circbuff successfully implemented, also with templates. all tests green.

- Moving on to actually using it:

### workflow
- [x] Define ClimateSample and the climate history interface.
- [x] Implement the history service using your circular buffer.
- [x] Connect it to successful climate measurements.
- [x] Verify the stored measurements via serial output.
- [x] Add the history API endpoint.
- [x] Write Python integration tests.
- [] Display the history graph in BoardStatus.
- [] Experiment with larger buffers and PSRAM.
- [] Eventually investigate persistent storage in LittleFS.

### eod
- okay, pretty successful. circular buffer implemented as template class, and tested
- started working on climate-history implementation
- values are being stored

### next time
- continue working on climate-history
- finish implementing the api endpoint
- work on get_climate_sample()

## 20261216
- okay, skip the cat shop today, xmas presents are thought of, still to be ordered
- see how far we get today, graphing would be nice...
- continue with climate-history: get_climate_sample()
- figure out how to send as json list of climate-sample objects

### climate-history
Basic /api/climate/history works:
- [x] Make the small change to the existing handler.
- [x] Add meta data
- [x] Add the first four integration tests and get them green on Swift.
- [x] Implement and validate the optional limit parameter.
- [x] Add the limit tests.
- [x] Add the sensor-dependent and periodic recording tests.
- [x] Start displaying the history on the BoardStatus web page.

Further refinements
- [x] Set pointRadius: 0 to hide individual sample markers.
- [x] Set tension: 0 if you prefer straight lines between actual measurements rather than interpolated curves.
- [x] Add a history range selector using the limit parameter.
- [x] Display the number of available samples.
- [x] Add an empty-history message.
- [x] Experiment with axis scaling.
- [] Eventually use a proper time-based x-axis rather than formatted timestamp labels, so missing samples are represented by genuine gaps in time.

### eod
- well, that's very satisfying, both graphs are live :)

### next time
- continue refining the graphs (see above)

## 20261217
- most xmas presents ordered, cat food ordered, contacted stipglas, and made an appt for a haircut. 
- okay, I'm quite pleased how the last couple of days went. The circular buffer was a nice exercise, and gently coached through by chat. And then yesterday actually using it and producing some very nice graphs with very little effort.
- right, ever onwards
- work on the UI. climate history toolbar: getting a time range --> sample range (limit)

### axis scaling and time-based axes workflow
Climate history toolbar now working well (took just about all day). Further:

- [x] Experiment with grace and suggested axis limits.
- [x] Change the graph data to x/y coordinate objects.
- [x] Use a linear x-axis.
- [] Format the axis ticks and tooltips.
- [] Experiment with spanGaps.
- [] Verify the graphs still behave nicely on the phone.
- [] Fix page refresh bug (limit=infinity)

### eod
- so climate history toolbar is working
- playing around with the x-axis (time)
- managed to introduce a page refresh bug, but it should be easy to solve (call to getSampleInterval() should check return value before passing to the api)

### next time
- finish playing with the x-axis
- wondering about a show/hide button on the whole history?
- then the graphs are prob good-enough
- continue on with psram and larger buffers and prob csv files too

## 20261218
- Bit of time before Berhane kicks me out, then H back this evening.
- fix page refresh bug
- maybe skip fooling around with the rest of the graphs for now?
- would like to make a start on persistentent storage
- ah but prob good time to split off the climate javascript

- [x] fix refresh bug
- [-] check the number of x-axis things, seems too small now
- [x] tag it: call graphing done for now
- [x] split off javascript files as simple files
- [x] use javascript modules
- [x] add config.js
- [] start with storage experiments.

### Split status.js
#### config.js - production vs dev
- DEV_CONFIG
- PRODUCTION_CONFIG
- DEV_MODE
- export const CONFIG

#### boardstatus.js
- app init
- board status
- http handling

#### climate.js
- retrieveClimateHistoryConfig()
- getClimateSampleInterval()
- rangeToSamples()
- getClimateHistoryUrl()
- historyDurationSeconds()
- updateClimateHistoryInfo()
- retrieveClimateHistory()

#### climate-graphs.js
- TEMPERATURE_GRAPH_CONFIG
- HUMIDITY_GRAPH_CONFIG
- climateGraphOptions()
- createClimateGraph()
- updateClimateGraph()
- setClimateGraphXBounds()

### Storage Experiments

| Stage | Experiment   | What you'll learn   |
| ----- | ------------ | ------------------- |
| 1     | NVS / Arduino Preferences   | Persistent key/value storage    |
| 2     | LittleFS filesystem         | Mounting, partitions, file operations|
| 3     | Append and retrieve climate records | Serialization and sequential storage|
| 4     | Buffered writes             | Flash wear and write frequency  |
| 5     | Restore history after reboot| Initialization and recovery     |
| 6     | Bounded persistent history  | Retention, file rotation and storage limits |
| 7     | Integrate into BoardStatus  | Architecture and integration testing |


#### storage workflow
- [x] Inspect Swift's PlatformIO partition configuration.
- [x] Inspect the actual partitions at runtime.
- [x] Understand the available storage space.
- [x] Experiment with NVS and Arduino Preferences.
- [] Experiment with LittleFS.
- [] Move BoardStatus's web assets into LittleFS.
- [] Experiment with persistent climate records.
- [] Integrate persistent climate history into BoardStatus.

### notes
- Preferences: Espressif docs show example of using a special "nvtInit" key to determine if the namespace exists, not particularly useful for a simple counter, but for future reference...

### eod
- okay so most display bugs are ironed out. 
- still to do for graphs
    - fix tooltips (displays timestamp not time)
    - tind some sane values (stepSize?) for x-axis
- fooled around with Preferences

### next time
- start experiments with LittleFS
- continue with storage workflow

## 20261219
- Hmm maybe a few hours. 
- Have been mulling how boardstatus currently works. Not particularly efficient, as devices have to poll the server. But most of the time it's just a few measurements that have changed.
- Have decided to implement logging before doing storage. 
- After storage next topic is mqtt

### Logging

- [x] Investigate native ESP-IDF logging.
- [x] Establish compile-time filtering behaviour.
- [x] Establish runtime filtering behaviour.
- [x] Implement platform-independent logging level management.
- [x] Pass the eight initial unit tests.
- [x] Expand tests to cover the complete filtering matrix.
- [x] Implement convenience macros.
- [x] Test runtime filtering on Swift.
- [x] Investigate component-specific filtering.
- [x] Integrate logging into BoardStatus.
- [] Persistent log output                        
- [] Remote logging via MQTT                      

### eod
- okay logging is almost implemented
- works in logging_test
- next is to get more unit tests for the macros

### next time
- ask chat for the next set of tests (macros)
- conponent-specific filtering
- storage

## 20261220
- a bit of time. gotta clean up the lounge room
- next step is more runtime testing on Swift, change logging_test

### Runtime filtering on swift
|  | Runtime level | Expected log messages |
|--| ------------- | --------------------- |
|☑️| NONE          | 0                     |
|☑️| ERROR         | 1                     |
|☑️| WARNING       | 2                     |
|☑️| INFO          | 3                     |
|☑️| DEBUG         | 4                     |
|☑️| VERBOSE       | 5                     |
|☑️| TRACE         | 6                     |
|☑️| WARNING       | 2                     |
|☑️| NONE          | 0                     |

### Component-level filtering
- [x] Extend the public interface and define its semantics.
- [x] Write the basic component-specific unit tests.
- [x] Implement the storage and lookup mechanism.
- [x] Implement updating and removing overrides.
- [x] Test capacity limits and invalid tags.
- [x] Test tag comparison and string ownership.
- [x] Introduce thread safety.
- [x] Expand the filtering matrix to cover component overrides.
- [x] Update the logging macros.
- [x] Test component-specific filtering on Swift.

## 20261221
- ugh, stopped in the middle of writing logger_component and can't think of much else.
- right, I'm a little confused about the implementation
    - chat seems to imply that I implement my own internal array. 
    - but I wonder if std::array might be saner
    - in any case, it's a good exercise, so I'll do it anyway. Sure to be lots of things wrong with it (eyeroll)
    - anyway I'll put it in logger_component, but there's a couple of confusing things about a sep file? And in reality if I was really doing this I assume it would be with a templated class.

### Component-level filtering
- First-cut done, initial round of tests passed, but of course there's things to be fixed :)

- [x] Implement basic component-specific filtering.
- [x] Pass the initial component-specific tests.
- [x] Add the missing NONE message test and fix filtering.
- [x] Eliminate redundant searches and checks.
- [x] Extract ComponentLogLevels into a class.
- [x] Confirm all existing logger tests still pass.
- [x] Add independent component storage tests.
- [x] Implement and test tag validation.
- [x] Test capacity limits and slot reuse.
- [x] Test tag comparison and string ownership, independent instances
- [x] Introduce thread safety.
- [x] Test thread safety.
    - [x] native concurrent unit tests with std::tread
    - [x] native testing with TestSanitizer
    - [x] concurrent freertos tasks on Swift
- [x] Expand the component filtering matrix.
- [x] Update macros and test on Swift.

### eod
- phew, slogging through it. Took quite a while to figure out the implementation, which was wildly inefficient at first. But it has been streamlined and the logic was basically correct. Things learnt: trust my internal functions, and actually look at what you're calling (and why)
- Still the ComponentLogLevels class is now pretty good (single thread), and I start to feel a little bit more comfortable with c++
- single-threaded component log levels storage is tested

### next time
- next will be thread-safe version
- basically taking much longer than I anticipated (of course) but I'm learning good stuff

## 20261222
- still have a few xmas things to organise, but nothing urgent

#### Thread Safety
- ComponentLogLevels is responsible for its own thread safety, It owns a mutex and protects its storage. 
```
ComponentLogLevels
    private:
        component_levels
        mutex

    public:
        put()       -- protected
        get()       -- protected
        remove()    -- protected
        clear()     -- protected
        size()      -- protected
        is_empty()  -- protected
        capacity()  -- no protection needed
```
- Start with std::mutex and lock_guard. Investigate RAII
```
# When the lock object is constructed, it acquires the mutex. When the object goes out of scope, including early returns, its destructor releases the mutex.

std::lock_guard<std::mutex> lock(mutex);
```
- Two Puzzles
    1. Nested locking. Have a think about which functions should acquire locks and which should assume that the caller already holds the lock.
    1. Const-correctness. How can a const member function acquire a mutex belonging to its object? Check out `mutable`.

- Nested locking. Ah okay, protecting access to individual bits won't help. The whole **operation** must be protected. So put() acquires the lock and empty_index() et al assume that the caller has the lock.

### notes
- okay all the tests are complete, back to using it in boardstatus
- Suggested logging levels

| Level   | Typical usage                                             |
| ------- | --------------------------------------------------------- |
| ERROR   | Sensor failure, unsuccessful HTTP request                 |
| WARNING | WiFi disconnected, unexpected but recoverable condition   |
| INFO    | Service started, IP address acquired, sensor initialised  |
| DEBUG   | API request received, weather retrieval started           |
| VERBOSE | Individual climate readings, detailed request information |
| TRACE   | Buffer indices, internal processing steps                 |

- grunt changing CORE_DEBUG_LEVEL to 5 floods us with all sorts of unwanted messages

#### custom logging backend
- [x] Implement the minimal Serial backend.
- [x] Verify message formatting and caller information.
- [x] Make output thread-safe.
- [x] Dual-core output test
- [x] Filename extraction
- [x] Truncation handling
- [x] Implement the independent compile-time ceiling.
- [x] Repeat the existing macro tests.
- [x] Resume BoardStatus integration.

#### boardstatus tasks
- [x] implement custom logging backend
- [x] include logging_esp32.h in boardstatus
- [] initalise application and component logging
- [] add component logging
    - [x] Climate
    - [x] Weather
    - [x] Networking
    - [x] WebServer
    - [x] Heartbeat
- [x] Move Heartbeat to somewhere else

### eod
- logging implementation complete and thoroughly tested
- and it's thread safe
- unfortunately using the ESP macros results in a ton of irrelevant messages
- so sidetrack to implementing a custom backend for the actual logging
- basic implementation is complete, but

### next time
- make the backend thread-safe
- deal with the rest

## 20261223
- hmm, good working habits developing. Every day start with the date and some notes (sometimes quite extensive). Almost every day end with eod summary. It does seem to help keeping me on track.
- okay, let's finish the custom logging backend.

### eod
- phew, that's done, tested and integrated.
- output is saner and controllable, component-level logging is very neat and was worth doing.
- okay, finally...

### next time
- move on to persistent storage 

## 20261224
- after mulling it over (and dreaming about it), have decided to implement a minimal logging API, so that the debug levels can be changed at runtime (remember, there's a whole bunch of test that prove that works).
- Keep it as simple as possible, and use Postman to interface to it. No web i/face. 

### Loglevel api workflow
- [x] Implement LogLevel-to-string conversion
- [x] Implement string-to-LogLevel conversion with validation
- [x] Implement GET handler
- [x] Run retrieval tests
- [x] Implement POST handler
- [x] Run modification and independence tests
- [] Implement input validation and error responses
- [] Run complete integration test suite
- [x] Verify actual logging changes using Postman and Serial monitor

### eod
- okay, changing the loglevel with sane input works, and you can see the difference, quite neat.
- test suite is very slow, so check output next time
- but it's basically good enough

### next time
- ah there's some invalid tag errors. 
oh yeah, I haven't validated the tag yet, so ...
- logging-api tests, all pass except for invalid tag tests. But it's good enough for my purposes now, so add invalid tag tests to the backlog.
- And move on!

## 20261226
- xmas done and dusted!
- okay, invalid-tag tests don't pass, was tempted to put on the backlog, but it shoulnd't take long to fix.
- ah, except the test is a bit confused. the logging-api tests were so sloooooow because mdns was being used, but climate-api test uses base_url passed in on the command line (better), so 
    - [x] need to fix tests first
    - [x] Expose tag validation through the logger interface.
    - [x] Validate tags in the GET and POST handlers.
    - [x] Run the invalid-tag tests.
    - [x] Improve the API test fixture and check performance.
    - [x] Run the complete regression suite.
    - [x] Commit and close the logging chapter.
    - [x] Start littlefs_test.cpp.    

### test-integration organisation
```
test_integration/
    conftest.py
        base_url
        client
        climate_expected
        get_status
        restore_led

    test_logging_api.py
        logging_url
        get_level
        set_level
        restore_default_level
        assert_level_response
        test_...

    test_climate.py
        get_climate
        test_...
```

### LittleFS experiments and climate history

The first milestone is simply that Swift remembers its climate history after being unplugged.

#### Fundamentals
Standalone experiment, rather than BoardStatus integration.

- [x] Mount and unmount the filesystem.
- [x] Inspect total and used space.
- [x] Create, write, read and append to files.
- [x] List files and directories.
- [x] Rename and delete files.
- [x] Verify persistence after restart and power cycling.
- [x] Investigate file modes, return values and error handling.

#### Structured data storage

Experiment with storing dummy climate samples in two formats:

- [x] Text records (CSV).
- [x] Fixed-size binary records.

- [x] Write and read binary ClimateReading records.
- [x] Compare actual file sizes using file.size().
- [x] Append additional records to both formats.
- [x] Retrieve just the last two binary records using seek().
- [x] Deliberately create an incomplete final record and see how you can detect it.

Investigate file sizes, serialisation, deserialisation, seeking to particular records and retrieving the last N records.

I'd try both formats for the educational value before choosing one.

#### Design the storage module

Think about the interface before the implementation, as we did with the circular buffer.

**How should callers append samples, retrieve records, query storage usage and handle failures?**
Ideally, the climate module shouldn't need to know anything about LittleFS.

#### Reliable and bounded storage

This is probably the most interesting stage.

- [] Batch writes rather than necessarily writing every sample.
- [] Investigate flushing and closing files.
- [] Handle interrupted writes and incomplete records.
- [] Establish a maximum storage capacity.
- [] Implement retention or file rotation.
- [] Consider concurrent access and flash wear.

Experiment with deliberately interrupted writes and restarts.

#### BoardStatus integration

- [] Persist real climate samples alongside the existing circular buffer.
- [] On startup, retrieve the most recent stored samples and populate the circular buffer before serving history requests.
- [] Initially, no changes to the frontend should be necessary.

#### Extended historical data

Once everything is reliable, consider longer history ranges, CSV downloads, historical API queries and storage statistics on the BoardStatus page.

I'd regard this stage as optional for the first version.

### eod
- okay, logging finally finished and all integration tests pass
- and finally made a start on littlefs. 
- not bad, did the basic read/write/append experiments.
- wrote out a csv file, using printf() and sscanf()
- and then tried a binary file, not nearly as scary as I thought, and offers many advantages (seek())
- current experiment is a bit shonky, there are 2 parts: binary_file() and append_and_seek(). lot of duplication between them, probably worth straightening out
- oh, and I forgot to make the spring rolls

### next time
- carry on with the binary experiments, I've complete the "good" tests, but what heppens when records are incomplete? 

- [] fix binary_file() and append_and_seek()
- [] Empty file.
- [] File containing only one record, when requesting two.
- [] Requesting more records than are available.
- [] Appending just five bytes of a record and detecting the incomplete record.
- [] Resetting Swift and retrieving the previously stored readings without rewriting the file.

Then continue with: design storage module

## 20261227
- no time today, but thinking about storage (of records, not file manipulation)

### RecordStore brainstorming
```
template <typename T>
class RecordStore {
public:
    explicit RecordStore(const char* path);

    const char* path() const;
    const char* full_path() const; // for littlefs posix 

    bool exists() const;
    bool create();
    bool remove();

    std::size_t file_size() const;
    std::size_t record_count() const;

    bool append(const T& record);
    bool append(const T* records, std::size_t count);

    // convenience functions which call read()
    std::size_t first(T* records, std::size_t count);
    std::size_t last(T* records, std::size_t count);

    std::size_t read(
        std::size_t start_index,
        T* records,
        std::size_t count
    );
};

// Good idea to use a version number, so allow a file header (12 bytes currently)
struct RecordFileHeader {
    char magic[4];
    uint16_t version;
    uint16_t record_size;
    uint32_t record_type;
};

enum class RecordType : uint32_t {
    UNKNOWN = 0,
    CLIMATE = 1,
    NOISE   = 2,
    ENERGY  = 3
};

constexpr uint32_t CLIMATE_RECORD_TYPE = 1;
constexpr uint16_t CLIMATE_RECORD_VERSION = 1;

RecordStore<ClimateReading> climate_store(
    "/climate.bin",
    CLIMATE_RECORD_TYPE,
    CLIMATE_RECORD_VERSION
);
```

#### RecordStore ctor
std::string path_;
std::string posix_path_;


Consider how you would:
- Initialise both strings in the constructor.
- Construct the second from the mount point and the first.
- Ensure that the caller cannot subsequently change either path.
- Avoid needing a custom destructor.
I'd be quite comfortable using std::string here, incidentally. These are small, long-lived strings constructed once per store, rather than repeatedly allocated temporary strings in a frequently executed loop.

This is a good opportunity to experiment with constructor initialiser lists and member initialisation order. There's a small but important C++ rule concerning that last point which is worth looking up.

And notice that constructing the paths doesn't require LittleFS to be mounted yet. Your constructor can still be entirely concerned with configuration, without performing any filesystem operations. 

## 20261228
- got one of the new boards talking yesterday. Meet Heron, almost exactly the same as Wren but uses a UART port (which seems fractionally quicker). BoardStatus works and can now leave Swift alone for a while.
- tidied up pio.ini. moved (and renamed) all the wokwi stuff, got enough real boards to play with
- re BoardStatus, I can see the value of adding an api to find out the dir listing, file sizes etc, but not now.

### today's experiments
- [x] Reorg littlefs_test so it's a little saner
- [x] Boundary conditions: 
    - [x] empty file, 
    - [x] single record, 
    - [x] requesting more records than are available.
- [x] Persistence: 
    - [x] restart and power-cycle Heron, 
    - [x] then retrieve records without recreating the file.
- [x] Incomplete records: 
    - [x] deliberately append a few stray bytes 
    - [x] and detect the misalignment.
    - [x] what guarantees can append() provide?
        - detect if record was incomplete 
- [x] Recovery: 
    - [x] investigate truncation and 
    - [x] verify that subsequent appends remain correctly aligned.
- [] File headers: 
    - [] start new test file: littlefs_header_test.cpp, duplicate structs and functions, but without all the excess fluff and rewriting of the read/write functions
    - [] write and retrieve the proposed 16-byte header,
        - [x] Write a header when creating a file.
        - [] Validate the header before reading or appending.
        - [] Reject incompatible files and log an appropriate error.
        - [] Leave existing incompatible files untouched.
    - [] including deliberately incompatible versions and record types.

Then start working on the RecordStore class

### eod
- got through most of the experiments.
- now working on header, have written it and can skip it on read

### next time
- but now need to work on validation before read/write
- and the remainder of the experiments from today
- then RecordStore

## 20261229
- okay, keep working on the header: retrieve and validate

### header validations
- [x] Correct header, no records	Valid
- [x] Correct header, several records	Valid
- [x] Empty file	Invalid
- [x] Incomplete header	Invalid
- [] Incorrect magic	Invalid
- [] Incorrect header version	Invalid
- [] Incorrect record version	Invalid
- [x] Incorrect record type	Invalid
- [] Incorrect record size	Invalid
- [] Correct header, incomplete final record	Valid header

- okay that's good enough. When I get back from lunch start on the RecordStore class

### RecordStore: Proposed TDD stages
- [x] Construction, configuration and path ownership
- [x] File creation, existence and removal
- [x] Header writing, reading and validation
    - [x] header definition and writing
    - [x] header reading
    - [x] header validation
- [x] File size, record count and alignment
- [x] Appending single and multiple records
- [x] Reading records by index, first and last
- [x] Boundary conditions and invalid operations
- [x] Incomplete record recovery
- [x] Thread safety
- [x] Heron integration and persistence tests

Think about, future work:
- [x] Batch writes rather than necessarily writing every sample.
- [x] Investigate flushing and closing files.
- [x] Handle interrupted writes and incomplete records.
- [] Establish a maximum storage capacity.
- [] Implement retention or file rotation.
- [] Consider concurrent access and flash wear.

Experiment with deliberately interrupted writes and restarts.

#### BoardStatus integration

- [] Persist real climate samples alongside the existing circular buffer.
- [] On startup, retrieve the most recent stored samples and populate the circular buffer before serving history requests.
- [] Initially, no changes to the frontend should be necessary.

### eod
- okay, made some backward and forwards progress.
- seems like we somehow decided to use all posix functions instead of the arduino ones.
- OTOH it's more portable (can test on mac and esp), but means more messing around trying to figure out the way to do it, even after all the messing around yesterday
- anyway, it's not a big problem
- basic recordstore creation, existence and removal tests work
- have started working on writing the header

### next time
- fix bugs in write_header
- make a logger_native so logging works again
- log errno, not nec. log_error(), depends....

## 20261230
- clean up the chaos of yesterday, fix write_header(), 
- fix logging

### logging reorg for logging_native
- [x] Move the macros and log_message() declaration into logger.h.
- [x] Move the Arduino include into logger_esp32.cpp.
- [x] Update existing consumers to include logger.h.
- [x] Verify the existing ESP32 logging tests still pass.
- [x] Implement logger_native.cpp.
- [x] Adjust the native build configuration.
- [x] Test actual logging output and filtering natively.
- [x] Introduce logging into RecordStore.

- logging reorged and fixed, moved stuff around and added logging_native
- working on record-store: create() with header working
- but tests need reorg, before moving on

- [x] reorg test-record-store
- [x] rewrite ? metadata tests
- [x] move on to file size tests

### eod
- didn't get quite as much done as I would have liked, but too tired to finish
- logger reorganised
- test-record-store reorganised (and much saner)
- completed header and metadata tests
- working on append
- successful-appends work, but getting stuck on nullptr and count=0

### next time
- sort out nullptr and count=0
- [x] complete boundary tests
- [x] invalid destination

## 20261231
- yeah, I think I was just super tired, nullptr/count=0 is simple enough
- make sure the file is valid and aligned before attempting to write
- starting to get curious about a RAII implementation, poss a worthwhile sidetrack?
- start to throw together a design-notes.md. The "contracts" are a good idea to centralise

### standalone native c++ 
```
$ cd playground
# create raii.cpp
$ clang++ -std=c++17 -Wall -Wextra -g raii.cpp -o raii && ./raii
```

### getting to grips with RAII
- have made FileDescriptor into a RAII class
- now to integrate it into RecordStore

- [x] Include FileDescriptor and resolve header/linkage issues
- [x] Convert public read_header()
- [x] split record_store into .h/tpp
- [x] Convert read()
- [x] Convert append()
- [] Convert create()
- [x] Remove obsolete descriptor-management helpers, eg open-existing
- [x] Run full native test suite
- [x] Verify on Heron

### eod
- okay, getting too tired to think properly
- have started with changing read_header() to use FileDescriptor
- basically works, but it would be nice to change open_existing_file() to return the FileDesc
- something something copy elision?? test it in playground

### next time
- check out copy elision and how it helps open_existing_file()
- get record_store.cpp working
- continue with raii integration

## 20270101
- okay, getting a bit lost, where are we?
- Storage: basic operations are working, but running into potential bugs with the "valuable" file-descriptors
- this is a good opportunity to learn and implement RAII
- I've experimented with raii, have a basic understanding, and am starting to use it in RecordStore
- really have to deal with the email problem soon, but not today

### split record_store file
Ah the problem is that it's a templated class:

- [x] Rename record_store.cpp to record_store.tpp.
- [x] Remove any inclusion of record_store.h from the .tpp.
- [x] Include the .tpp at the bottom of record_store.h.
- [x] Ensure all required standard library headers are included.
- [x] Remove any explicit reference to record_store.cpp from your PlatformIO source filters.
- [x] Run the native tests again.

### recordstore thread safety
The rules are:
- Public filesystem operations acquire the mutex once.
- Private implementation helpers assume the caller holds the mutex.
- Internal operations must not call public locking functions while holding the mutex.
- The mutex remains held for the entire logical operation.

- [x] Add mutex and refactor metadata functions
- [x] Refactor header reading and validation
- [x] Protect create() and remove()
- [x] Protect append()
- [x] Protect read(), first() and last()
- [x] Protect recover()
- [x] Run native concurrent tests
- [x] Run ThreadSanitizer
- [x] Test concurrent access on Heron

I'd start with just file_size(), exists(), record_count() and is_aligned(). Have a look at their dependencies and decide which private helpers you actually need.

### RecordStore device verification
Will it work on a real device?
- [x] Compile and run RecordStore on Heron
- [x] Create a climate record file
- [x] Append and retrieve records
- [x] Verify persistence across restarts
- [x] Recover a deliberately incomplete record
- [x] Exercise concurrent FreeRTOS tasks
- [] Integrate into BoardStatus on Swift

### boardstatus integration
- [x] Unify ClimateSample and ClimateReading
- [x] Declare the persistent RecordStore
- [x] Implement setup_climate_history()
- [x] Extend record_climate_sample()
- [x] Verify real readings are being persisted on Swift
- [x] Restore CircularBuffer from persistent storage
- [x] Verify graphs across restarts
- [] Handle persistent storage failures
- [] Separate data and web asset partitions
- [] Implement retention policy

### eod
- phew, what a day
- finished implementing the recordstore, it's (prob) thread-safe
- it's been refactored to use the RAII FileDescriptor, so no more headaches about forgetting to close the file
- and it's been integrated into boardstatu, and appears to be working

### next time
- need to test edge cases 
- prob need an easy way of deleting the file (filesystem api?)
- retention
- "last 2 hours" doesn't work 

#### Restoration and integration
- [] First startup with no persistent file
- [] Restart with fewer than 240 samples
- [] Restart with exactly 240 samples
- [] Restart with more than 240 samples
- [] Check restored graphs and subsequent sampling
- [] Check stack usage during restoration
- [] Verify RAM-only operation if storage fails

#### Storage limits and reliability
- [] Investigate LittleFS total, used and free space
- [] Measure actual append latency on Swift
- [] Decide on a maximum storage allowance
- [] Investigate behaviour when the filesystem is full
- [] Define a policy for failed or partial appends
- [] Separate persistent data from web assets

#### Retention and rotation
- [] Decide on the desired retention period
- [] Compare file rotation strategies
- [] Implement bounded persistent storage
- [] Test rotation and recovery across restarts

## 20270102
- mini diversion: implement some useful file utilities accessible via an API call

- [] Filesystem capacity and usage utilities
- [] Directory listing utilities
- [] Storage info and list API endpoints
- [] Safe development-only file deletion

- [] Generate climate history test fixtures
- [] Complete restoration verification
- [] Test filesystem limits and storage failures
- [] Separate web assets and persistent data
- [] Implement retention and file rotation
- [] Historical data retrieval and aggregation
- [] Historical graphs
- [] Storage administration UI

# ===> I AM HERE MARKER HERE AM I <===
# ===> I AM HERE MARKER HERE AM I <===
# ===> I AM HERE MARKER HERE AM I <===
# ===> I AM HERE MARKER HERE AM I <===
# ===> I AM HERE MARKER HERE AM I <===


## Useful linkss
- Table generator: https://tabletomarkdown.com/generate-markdown-table/
- Markdown tree structure: https://devtool.tech/en/tree

- Arduino LangRef: https://docs.arduino.cc/language-reference/
- Espressif ESP-32: https://docs.espressif.com/projects/arduino-esp32/en/latest/index.html
- PlatformIO: https://docs.platformio.org/en/latest/ 
- Wokwi: https://docs.wokwi.com/

- ArduinoJson: https://arduinojson.org

- ESP32 libraries ref: https://avantmaker.com/references/esp32-arduino-core-index/esp32-littlefs-library/

## Things learned / reminders

- setup() runs once after boot/reset; loop() then repeats.
- Serial monitor may miss early output even though setup() ran.
- millis() is useful for scheduling without blocking.
- I2C devices share SDA/SCL and have addresses.
- NeoPixel setPixelColor() updates the buffer; show() sends it.
- Store experimental programs outside src/ if they contain their own
  setup()/loop(), because PlatformIO compiles all .cpp files in src/.

- wokwi license key: 

JnU9NDc0ODcyMjA4NTM1MTk4NzIxJm49amVubmllJTQwaWNlZG1vbWVudHMuY29tJmU9amVubmllJTQwaWNlZG1vbWVudHMuY29tJng9MjAyNjEyMjUAfUuvrAvDdlGniKPYr9p3DqS5wq341BM8cxdT8wD9jM48Hd8CQ8j5A3LWf4WRA3PmszeDZqpruNFPD3noAqBSt7xYqkiUs0AwkZNZZHpvcV7j7baVJAq7C_P0yuu24pvfJNq20JC0kAJf5V2jakV_P30J_S_PTKPa4rSrwsZRFAeGKh70SwBDKMyeurYfvy4pSPKenm9bXeoodZ5RVIAxH_Ppc73qvn45VzsklfvXcsPrvS3qqEg5GQxiOeh99Mluh_SktOgsAeTDsZYzo2ELBbd7ycVRgEPBRWGEm3ay_PsZmfkTLAXIcJQ_SLBaDFSFUoYd80tpeXddN0zr4V6YlwG02eYd8g