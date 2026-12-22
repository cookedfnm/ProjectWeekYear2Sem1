#include "processing.h"
#include "adc.h"
#include "main.h"
#include "arm_math.h"
#include <math.h>

#define PI 3.14159265359f

static float fft_input[ADC_N];
static float fft_output[ADC_N];

static arm_rfft_fast_instance_f32 fft;


// Initialise FFT
void Processing_Init(void)
{
    if (arm_rfft_fast_init_f32(&fft, ADC_N)
        != ARM_MATH_SUCCESS)
    {
        Error_Handler();
    }
}


// Calculate dominant frequency
float Processing_GetFrequency(const uint16_t *samples)
{
    float mean = 0.0f;
    float max_power = 0.0f;
    uint32_t peak_index = 0;

    // Step 1: Calculate DC offset
    for (int i = 0; i < ADC_N; i++)
    {
        mean += samples[i];
    }

    mean /= ADC_N;


    // Step 2: Remove DC offset and apply Hann window
    for (int i = 0; i < ADC_N; i++)
    {
        float window = 0.5f - 0.5f *
            cosf(2.0f * PI * i / (ADC_N - 1));

        fft_input[i] = (samples[i] - mean) * window;
    }


    // Step 3: Perform FFT
    arm_rfft_fast_f32(&fft,
                      fft_input,
                      fft_output,
                      0);


    // Step 4: Find the dominant frequency bin
    for (int k = 1; k < ADC_N / 2; k++)
    {
        float real = fft_output[2 * k];
        float imag = fft_output[2 * k + 1];

        float power = real * real + imag * imag;

        if (power > max_power)
        {
            max_power = power;
            peak_index = k;
        }
    }


    // Step 5: Convert FFT bin into frequency
    float frequency =
        (float)peak_index * ADC_FS / ADC_N;

    return frequency;
}


// Calculate Doppler speed in m/s
float Processing_GetSpeed(float frequency,
                          float carrier_frequency)
{
    if (carrier_frequency <= 0.0f)
    {
        return 0.0f;
    }

    float speed = (299792458.0f * frequency)
                  / (2.0f * carrier_frequency);

    return speed;
}
