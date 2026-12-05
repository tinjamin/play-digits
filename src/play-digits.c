// TODO:
// - [x] rewrite program using solely the high level engine API
// - [ ] have waveform mimic instruments (https://yld.me/ciHP)
// - [ ] building various chords
// - [ ] add effect nodes in the engine

#define MINIAUDIO_IMPLEMENTATION
#include "../include/miniaudio.h"
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

#define MELODY_FORMAT           ma_format_f32
#define MELODY_CHANNELS         2
#define MELODY_SAMPLE_RATE      96000 
#define MELODY_WAVEFORM         ma_waveform_type_triangle
#define MELODY_AMPLITUDE        0.25
#define MELODY_NUM_WAVEFORMS    1
#define MELODY_NUM_SOUNDS       1

#define CHORD_FORMAT            ma_format_f32
#define CHORD_CHANNELS          2
#define CHORD_SAMPLE_RATE       96000 
#define CHORD_WAVEFORM          ma_waveform_type_sine
#define CHORD_AMPLITUDE         0.1
#define CHORD_NUM_WAVEFORMS     3 // number of notes within a chord
#define CHORD_NUM_SOUNDS        3 // always same as CHORD_NUM_NOTES

#define NUM_WAVEFORMS           MELODY_NUM_WAVEFORMS+CHORD_NUM_WAVEFORMS
#define NUM_SOUNDS              MELODY_NUM_SOUNDS+CHORD_NUM_SOUNDS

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

void clean_up(ma_engine* pEngine, ma_sound* pSounds, ma_waveform* pWaveforms, int num_sounds, int num_waveforms) {
    ma_engine_uninit(pEngine);

    if (pSounds != NULL) {
        for (int i = 0; i < num_sounds; i++) {
            ma_sound_uninit(&pSounds[i]);
        }
    }

    if (pWaveforms != NULL) {
        for (int i = 0; i < num_waveforms; i++) {
            ma_waveform_uninit(&pWaveforms[i]);
        }
    }
}

int check_result(ma_result result, ma_engine* pEngine, ma_sound* pSounds, ma_waveform* pWaveforms, int num_sounds, int num_waveforms) {
    if (result != MA_SUCCESS) {
        fprintf(stderr, "Error: %d\n", result);
        clean_up(pEngine, pSounds, pWaveforms, num_sounds, num_waveforms);
        return result; // bad
    }

    return 0; // good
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
    ma_engine engine;

    ma_waveform_config melody_waveform_config;
    ma_waveform_config chord_waveform_config;

    // melody waveforms/sounds are always before chord waveforms/sounds in the array
    ma_waveform waveforms[NUM_WAVEFORMS];
    ma_sound sounds[NUM_SOUNDS];

    // melody and chord waveform configuration
    melody_waveform_config = ma_waveform_config_init(
                             MELODY_FORMAT,
                             MELODY_CHANNELS,
                             MELODY_SAMPLE_RATE,
                             MELODY_WAVEFORM,
                             MELODY_AMPLITUDE,
                             0);

    chord_waveform_config  = ma_waveform_config_init(
                             CHORD_FORMAT,
                             CHORD_CHANNELS,
                             CHORD_SAMPLE_RATE,
                             CHORD_WAVEFORM,
                             CHORD_AMPLITUDE,
                             0);

    // melody and chord waveform initialization
    for (int i = 0; i < NUM_WAVEFORMS; i++) {
        result = (i < MELODY_NUM_WAVEFORMS) ? ma_waveform_init(&melody_waveform_config, &waveforms[i])
                                            : ma_waveform_init(&chord_waveform_config,  &waveforms[i]);
        if (check_result(result, NULL, NULL, waveforms, 0, i) != 0) return EXIT_FAILURE;
    }

    // initialize engine
    result = ma_engine_init(NULL, &engine);
    if (check_result(result, &engine, NULL, waveforms, 0, NUM_WAVEFORMS) != 0) return EXIT_FAILURE;

    // sound initialization
    for (int i = 0; i < NUM_SOUNDS; i++) {
        result = ma_sound_init_from_data_source(&engine, &waveforms[i], 0, NULL, &sounds[i]);
        if (check_result(result, &engine, sounds, waveforms, i, NUM_WAVEFORMS) != 0) return EXIT_FAILURE;
    }

    // start sounds
    for (int i = 0; i < MELODY_NUM_SOUNDS+CHORD_NUM_SOUNDS; i++) {
        result = ma_sound_start(&sounds[i]);
        if (check_result(result, &engine, sounds, waveforms, NUM_SOUNDS, NUM_WAVEFORMS) != 0) return EXIT_FAILURE;
    }

    FILE* input_file = fopen(argv[1], "r");

    if (input_file == NULL) {
        perror("fopen");
        check_result(FAILED_TO_OPEN_FILE, &engine, sounds, waveforms, NUM_SOUNDS, NUM_WAVEFORMS);
        return FAILED_TO_OPEN_FILE;
    }

    // walk through each digit in file
    int digit = fgetc(input_file);
    while (digit != EOF && digit != '\n') {
        digit -= '0'; // char to int

        // play melody notes for 0-6
        if (digit >= 0 && digit <= 6) {
            ma_waveform_set_frequency(&waveforms[0], notes[digit]);
        }
        // play chord for 7-9 until next occurence of 7-9
        else if (digit >= 7 && digit <= 9) {
            switch (digit) {
                case 7:
                    // C major
                    ma_waveform_set_frequency(&waveforms[1], note0);
                    ma_waveform_set_frequency(&waveforms[2], note2);
                    ma_waveform_set_frequency(&waveforms[3], note4);
                    break;
                case 8:
                    // F major
                    ma_waveform_set_frequency(&waveforms[1], note3);
                    ma_waveform_set_frequency(&waveforms[2], note5);
                    ma_waveform_set_frequency(&waveforms[3], note0);
                    break;
                case 9:
                    // G major
                    ma_waveform_set_frequency(&waveforms[1], note4);
                    ma_waveform_set_frequency(&waveforms[2], note6);
                    ma_waveform_set_frequency(&waveforms[3], note1);
                    break;
            }
        }

        usleep(250000);
        digit = fgetc(input_file);
    }

    if (fclose(input_file) == EOF) {
        perror("fclose");
        check_result(FAILED_TO_CLOSE_FILE, &engine, sounds, waveforms, NUM_SOUNDS, NUM_WAVEFORMS);
        return FAILED_TO_CLOSE_FILE;
    }

    clean_up(&engine, sounds, waveforms, NUM_SOUNDS, NUM_WAVEFORMS);
    return EXIT_SUCCESS;
}
