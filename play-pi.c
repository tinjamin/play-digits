// TODO:
// - [ ] rewrite program using solely the high level engine API
// - [ ] building various chords
// - [ ] have waveform mimic instruments (https://yld.me/ciHP)
// - [ ] add effect nodes in the engine

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#define DEVICE_FORMAT      ma_format_f32
#define DEVICE_CHANNELS    2
#define DEVICE_SAMPLE_RATE 96000 

#define NOTE_WAVEFORM ma_waveform_type_triangle
#define AMPLITUDE 0.25
#define CHORD_AMPLITUDE 0.1
#define CHORD_WAVEFORM ma_waveform_type_sine
#define CHORD_WAVEFORM_SAMPLE_RATE 96000

#define NO_FILE_PATH            1
#define TOO_MANY_ARGUMENTS      2
#define FAILED_TO_OPEN_FILE     3
#define FAILED_TO_CLOSE_FILE    4

#define note0   261.63 // C
#define note1   293.66 // D
#define note2   329.63 // E
#define note3   349.23 // F
#define note4   392.00 // G
#define note5   440.00 // A
#define note6   493.88 // B

void clean_up(ma_device* pDevice, ma_waveform* pWaveform) {
    ma_device_uninit(pDevice);
    ma_waveform_uninit(pWaveform);
}

void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    ma_waveform_read_pcm_frames((ma_waveform*)pDevice->pUserData, pOutput, frameCount, NULL);
}

int main(int argc, char** argv) {
    if (argc < 2) {
        fprintf(stderr, "No file path passed to command.\n");
        return NO_FILE_PATH;
    }
    else if (argc >= 3) {
        fprintf(stderr, "Too many arguments.\n");
        return TOO_MANY_ARGUMENTS;
    }

    double notes[7] = {note0, note1, note2, note3, note4, note5, note6};
    ma_result result;
    ma_device_config device_config;
    ma_device device;
    ma_waveform waveform;
    ma_waveform_config wave_config;

    // device configuration and initialization
    device_config                   = ma_device_config_init(ma_device_type_playback);
    device_config.playback.format   = DEVICE_FORMAT;
    device_config.playback.channels = DEVICE_CHANNELS;
    device_config.sampleRate        = DEVICE_SAMPLE_RATE;
    device_config.dataCallback      = data_callback;
    device_config.pUserData         = &waveform;

    result = ma_device_init(NULL, &device_config, &device);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Failed to initialize device.");
        return result;
    }

    // waveform configuration and initialization
    wave_config = ma_waveform_config_init(
                  device.playback.format,
                  device.playback.channels,
                  device.sampleRate,
                  NOTE_WAVEFORM,
                  AMPLITUDE,
                  220);

    result = ma_waveform_init(&wave_config, &waveform);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Failed to initialize waveform.\n");
        clean_up(&device, NULL);
        return result;
    }

    ma_engine engine;
    ma_sound sound1;
    ma_sound sound2;
    ma_sound sound3;
    ma_waveform waveform1;
    ma_waveform waveform2;
    ma_waveform waveform3;

    ma_waveform_config waveform_chords = ma_waveform_config_init(
                                         ma_format_f32,
                                         2,
                                         CHORD_WAVEFORM_SAMPLE_RATE,
                                         CHORD_WAVEFORM,
                                         CHORD_AMPLITUDE,
                                         0);


    result = ma_engine_init(NULL, &engine);

    ma_waveform_init(&waveform_chords, &waveform1);
    ma_waveform_init(&waveform_chords, &waveform2);
    ma_waveform_init(&waveform_chords, &waveform3);

    ma_sound_init_from_data_source(&engine, &waveform1, 0, NULL, &sound1);
    ma_sound_init_from_data_source(&engine, &waveform2, 0, NULL, &sound2);
    ma_sound_init_from_data_source(&engine, &waveform3, 0, NULL, &sound3);

    ma_sound_start(&sound1);
    ma_sound_start(&sound2);
    ma_sound_start(&sound3);


    FILE* input_file = fopen(argv[1], "r");

    if (input_file == NULL) {
        perror("fopen");
        clean_up(&device, &waveform);
        return FAILED_TO_OPEN_FILE;
    }

    result = ma_device_start(&device);
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Failed to start device.");
        clean_up(&device, &waveform);
        return result;
    }

    // walk through each digit in file
    int digit = fgetc(input_file);
    while (digit != EOF && digit != '\n') {
        digit -= '0'; // char to int

        // play melody notes for 0-6
        if (digit >= 0 && digit <= 6) {
            ma_waveform_set_frequency(&waveform, notes[digit]);
        }
        // play chord for 7-9 until next occurence of 7-9
        else if (digit >= 7 && digit <= 9) {
            switch (digit) {
                case 7:
                    // C major
                    ma_waveform_set_frequency(&waveform1, note0);
                    ma_waveform_set_frequency(&waveform2, note2);
                    ma_waveform_set_frequency(&waveform3, note4);
                    break;
                case 8:
                    // F major
                    ma_waveform_set_frequency(&waveform1, note3);
                    ma_waveform_set_frequency(&waveform2, note5);
                    ma_waveform_set_frequency(&waveform3, note0);
                    break;
                case 9:
                    // G major
                    ma_waveform_set_frequency(&waveform1, note4);
                    ma_waveform_set_frequency(&waveform2, note6);
                    ma_waveform_set_frequency(&waveform3, note1);
                    break;
            }
        }

        usleep(250000);
        digit = fgetc(input_file);
    }

    if (fclose(input_file) == EOF) {
        perror("fclose");
        clean_up(&device, &waveform);
        return FAILED_TO_CLOSE_FILE;
    }

    clean_up(&device, &waveform);
    return EXIT_SUCCESS;
}
