#include <VolAnalyzer.h>

// Hardware configuration
constexpr uint8_t BASS_PIN = A1;
constexpr uint8_t RED_LED_PIN = 5;

// Dynamic response settings
constexpr float AMBIENT_K = 0.01f;
constexpr uint8_t NOISE_THRESHOLD = 3;
constexpr uint8_t PEAK_GAIN = 16;

constexpr uint8_t DECAY_STEP = 12;
constexpr uint32_t DECAY_INTERVAL = 5;

VolAnalyzer bass(BASS_PIN);

// State variables
float ambient = 0;
bool initialized = false;

uint8_t volume = 0;
uint8_t peak = 0;

uint32_t lastDecay = 0;

void setup()
{
    Serial.begin(115200);

    pinMode(RED_LED_PIN, OUTPUT);

    bass.setVolK(5);
    bass.setTrsh(20);
    bass.setVolDt(10);
    bass.setAmpliK(31);
    bass.setWindow(20);

    bass.setVolMin(0);
    bass.setVolMax(255);
}

void loop()
{
    const uint32_t now = millis();

    // Apply linear decay
    if (now - lastDecay >= DECAY_INTERVAL)
    {
        lastDecay = now;

        peak = peak > DECAY_STEP
            ? peak - DECAY_STEP
            : 0;
    }

    if (bass.tick())
    {
        volume = bass.getVol();

        // Initialize ambient level
        if (!initialized)
        {
            ambient = volume;
            initialized = true;
        }

        // Estimate ambient noise
        ambient += AMBIENT_K * (volume - ambient);

        // Extract positive deviation
        const int16_t delta =
            volume - static_cast<int16_t>(ambient);

        // Amplify peaks above ambient noise
        if (delta > NOISE_THRESHOLD)
        {
            const int16_t candidate =
                (delta - NOISE_THRESHOLD) * PEAK_GAIN;

            const uint8_t intensity = min(255, candidate);

            if (intensity > peak)
            {
                peak = intensity;
            }
        }

        // Serial Plotter
        Serial.print("Volume:");
        Serial.print(volume);

        Serial.print("\tAmbient:");
        Serial.print(ambient);

        Serial.print("\tPeak:");
        Serial.println(peak);
    }

    analogWrite(RED_LED_PIN, peak);
}