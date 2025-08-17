#include <Arduino.h>
#include <Control_Surface.h>
#include <U8g2lib.h>

//! CONFIG
const int MAX_VU = 127;
const int VU_DECAY = 5; // VU decay rate
const int VU_CLIP_THRESHOLD = 100;

// Instantiate display
U8G2_SH1106_128X64_NONAME_F_HW_I2C display1(U8G2_R0, /* reset=*/U8X8_PIN_NONE);
 
// Instantiate a MIDI Interface to use
USBMIDI_Interface midiUsb;

// Instantiate MIDI serial interface for downstream devices;
// HardwareSerialMIDI_Interface midiSerial(Serial1);

// Instantiate MIDI communication pipe
BidirectionalMIDI_Pipe midiPipe;

// VU Inputs
CCValue masterVU { {19, Channel_1} };
CCValue leftVU { {20, Channel_1} };
CCValue rightVU { {21, Channel_1} };

// BPM Inputs
CCValue leftBpmMSB { {22, Channel_1} };
CCValue leftBpmLSB { {23, Channel_1} };

CCValue rightBpmMSB { {24, Channel_1} };
CCValue rightBpmLSB { {25, Channel_1} };

// Cue and play-pause
NoteButton leftCue { 22, {MIDI_Notes::Ab[0], Channel_1} };
NoteButton leftPlay { 21, {MIDI_Notes::A[0], Channel_1} };

NoteButton rightCue { 20, {MIDI_Notes::Bb[0], Channel_1} };
NoteButton rightPlay { 19, {MIDI_Notes::B[0], Channel_1} };

// Left potentiometers
CCPotentiometer leftPots[] {
    // EQ_HIGH
    {A0, {MIDI_CC::Channel_Volume, Channel_1}},
    // EQ_MID
    {A1, {MIDI_CC::Channel_Volume, Channel_2}},
    // EQ_LOW
    {A2, {MIDI_CC::Channel_Volume, Channel_3}},
    // FILTER
    {A3, {MIDI_CC::Channel_Volume, Channel_4}}
};

// Initialize the Control Surface
void setup() {
    // * Initialize serial via USB
    Serial.begin(115200);

    // * Initialize display
    // Begin display
    display1.begin();

    // Draw welcome graphic
    display1.clearBuffer();
    display1.setFont(u8g2_font_boutique_bitmap_9x9_bold_t_gb2312b);
    const char* txt = "DECK-MIX";
    uint w = display1.getStrWidth(txt);
    display1.drawStr((display1.getWidth()/2)-(w/2), 10, txt);
    display1.sendBuffer();

    // * Configure MIDI pipeline
    // midiUsb | midiPipe | midiSerial;

    // * Initialize MIDI interface
    Control_Surface.begin();
}

// Loop control surface
uint peakLeftVu = 0;
uint peakRightVu = 0;
void loop() {
    // * Update MIDI
    Control_Surface.loop();

    // * BPM
    float leftBpm = (float)((leftBpmMSB.getValue() << 7) | leftBpmLSB.getValue()) / 100.0;
    float rightBpm = (float)((rightBpmMSB.getValue() << 7) | rightBpmLSB.getValue()) / 100.0;

    // * Update VU peaks
    // Left VU
    if (leftVU.getValue() > peakLeftVu) {
        peakLeftVu = leftVU.getValue() + 1;
    } else if (peakLeftVu > VU_DECAY) {
        peakLeftVu -= VU_DECAY;
    } else {
        peakLeftVu = 0;
    }

    // Right VU
    if (rightVU.getValue() > peakRightVu) {
        peakRightVu = rightVU.getValue() + 1;
    } else if (peakRightVu > VU_DECAY) {
        peakRightVu -= VU_DECAY;
    } else {
        peakRightVu = 0;
    }

    // * Update display
    display1.clearBuffer();
    
    // Left VU
    const uint vuWidth = 10;
    const uint vuMaxHeight = display1.getHeight();

    uint leftVuHeight = map(leftVU.getValue(), 0, MAX_VU, 0, vuMaxHeight);
    display1.drawFrame(0, 0, vuWidth, vuMaxHeight);
    display1.drawBox(0, vuMaxHeight - leftVuHeight, vuWidth, leftVuHeight);
    display1.drawBox(0, vuMaxHeight - map(peakLeftVu, 0, MAX_VU, 0, vuMaxHeight), vuWidth, 2);

    // Right VU
    uint rightVuHeight = map(rightVU.getValue(), 0, MAX_VU, 0, vuMaxHeight);
    display1.drawFrame(display1.getWidth() - vuWidth, 0, vuWidth, vuMaxHeight);
    display1.drawBox(display1.getWidth() - vuWidth, vuMaxHeight - rightVuHeight, vuWidth, rightVuHeight);
    display1.drawBox(display1.getWidth() - vuWidth, vuMaxHeight - map(peakRightVu, 0, MAX_VU, 0, vuMaxHeight), vuWidth, 2);

    // Draw BPM
    display1.setFont(u8g2_font_boutique_bitmap_9x9_bold_t_gb2312b);
    String leftBpmStr = String(leftBpm, 2);
    display1.drawStr(vuWidth + 1, display1.getHeight() - 9,leftBpmStr.c_str());

    String rightBpmStr = String(rightBpm, 2);
    uint rightBpmStrWidth = display1.getStrWidth(rightBpmStr.c_str());
    display1.drawStr(display1.getWidth() - vuWidth - rightBpmStrWidth - 1, display1.getHeight() - 9,leftBpmStr.c_str());

    // Send display data
    display1.sendBuffer();

    Serial.print(leftVU.getValue());
    Serial.print(",");
    Serial.print(rightVU.getValue());
    Serial.print(",");
    Serial.print(leftBpm);
    Serial.print(",");
    Serial.print(rightBpm);
    Serial.println();
}
