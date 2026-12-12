#include <math.h>

// Hardware configuration
constexpr uint8_t MICROPHONE_PIN = A0;
constexpr uint8_t RED_PIN = 9;
constexpr uint8_t GREEN_PIN = 10;
constexpr uint8_t BLUE_PIN = 11;

// DSP configuration
constexpr uint32_t SAMPLE_INTERVAL_US = 160;
constexpr float SAMPLE_RATE = 1000000.0f / SAMPLE_INTERVAL_US;

constexpr float LOW_CUTOFF = 340.0f;
constexpr float HIGH_CUTOFF = 800.0f;

// Measurement configuration
constexpr uint16_t WINDOW_SIZE = 200;
constexpr float NOISE_THRESHOLD = 8.0f;

// Color configuration
constexpr float COLOR_THRESHOLD = 0.82f;

// High-frequency filter coefficients
float highA = 0;
float highB = 0;

// Low-frequency filter coefficients
float lowA = 0;
float lowB = 0;

// Filter states
float previousRaw = 0;
float previousHigh = 0;

float previousRemainder = 0;
float previousMid = 0;

// Sampling state
uint32_t lastSample = 0;
uint16_t sampleCount = 0;

// Amplitude measurement
float rawMin = 0;
float rawMax = 0;

float lowMin = 0;
float lowMax = 0;

float midMin = 0;
float midMax = 0;

float highMin = 0;
float highMax = 0;

/**
 * @brief Converts a relative band amplitude to a PWM value.
 *
 * @param amplitude Band amplitude.
 * @param maximum Maximum amplitude across all bands.
 * @return Color intensity between 0 and 255.
 */
uint8_t getColor(float amplitude, float maximum)
{
    if (maximum <= 0)
    {
        return 0;
    }

    float ratio = amplitude / maximum;

    ratio = (ratio - COLOR_THRESHOLD) /
            (1.0f - COLOR_THRESHOLD);

    ratio = constrain(ratio, 0.0f, 1.0f);

    return static_cast<uint8_t>(255.0f * ratio);
}

void setup()
{
    Serial.begin(115200);

    pinMode(RED_PIN, OUTPUT);
    pinMode(GREEN_PIN, OUTPUT);
    pinMode(BLUE_PIN, OUTPUT);

    analogWrite(RED_PIN, 0);
    analogWrite(GREEN_PIN, 0);
    analogWrite(BLUE_PIN, 0);

    // Increase ADC sampling speed on ATmega328P
    // ADC prescaler = 64
    ADCSRA = (ADCSRA & 0xF8) | 0x06;

    // Calculate high-frequency filter coefficients
    const float kh =
        tan(PI * HIGH_CUTOFF / SAMPLE_RATE);

    highA = (1.0f - kh) / (1.0f + kh);
    highB = 1.0f / (1.0f + kh);

    // Calculate low-frequency filter coefficients
    const float kl =
        tan(PI * LOW_CUTOFF / SAMPLE_RATE);

    lowA = (1.0f - kl) / (1.0f + kl);
    lowB = 1.0f / (1.0f + kl);

    // Initialize filter states
    previousRaw = analogRead(MICROPHONE_PIN);
    previousRemainder = previousRaw;
}

void loop()
{
    const uint32_t now = micros();

    if (now - lastSample < SAMPLE_INTERVAL_US)
    {
        return;
    }

    lastSample = now;

    // Acquire the raw audio signal
    const float raw = analogRead(MICROPHONE_PIN);

    // Extract high frequencies
    const float high =
        highB * (raw - previousRaw) +
        highA * previousHigh;

    previousRaw = raw;
    previousHigh = high;

    // Extract remaining frequencies
    const float remainder = raw - high;

    // Extract mid frequencies
    const float mid =
        lowB * (remainder - previousRemainder) +
        lowA * previousMid;

    previousRemainder = remainder;
    previousMid = mid;

    // Extract low frequencies
    const float low = remainder - mid;

    // Measure signal amplitudes
    if (sampleCount == 0)
    {
        rawMin = rawMax = raw;
        lowMin = lowMax = low;
        midMin = midMax = mid;
        highMin = highMax = high;
    }
    else
    {
        rawMin = min(rawMin, raw);
        rawMax = max(rawMax, raw);

        lowMin = min(lowMin, low);
        lowMax = max(lowMax, low);

        midMin = min(midMin, mid);
        midMax = max(midMax, mid);

        highMin = min(highMin, high);
        highMax = max(highMax, high);
    }

    sampleCount++;

    if (sampleCount >= WINDOW_SIZE)
    {
        // Compute peak-to-peak amplitudes
        const float rawAmplitude = rawMax - rawMin;
        const float lowAmplitude = lowMax - lowMin;
        const float midAmplitude = midMax - midMin;
        const float highAmplitude = highMax - highMin;

        uint8_t red = 0;
        uint8_t green = 0;
        uint8_t blue = 0;

        if (rawAmplitude > NOISE_THRESHOLD)
        {
            // Find the dominant frequency band
            const float maximum = max(
                lowAmplitude,
                max(midAmplitude, highAmplitude));

            // Convert relative amplitudes to RGB
            red = getColor(lowAmplitude, maximum);
            green = getColor(midAmplitude, maximum);
            blue = getColor(highAmplitude, maximum);
        }

        // Update RGB LED
        analogWrite(RED_PIN, red);
        analogWrite(GREEN_PIN, green);
        analogWrite(BLUE_PIN, blue);

        // Serial Plotter
        Serial.print("Raw:");
        Serial.print(rawAmplitude);

        Serial.print("\tLow:");
        Serial.print(lowAmplitude);

        Serial.print("\tMid:");
        Serial.print(midAmplitude);

        Serial.print("\tHigh:");
        Serial.println(highAmplitude);

        // Start a new measurement window
        sampleCount = 0;
    }
}