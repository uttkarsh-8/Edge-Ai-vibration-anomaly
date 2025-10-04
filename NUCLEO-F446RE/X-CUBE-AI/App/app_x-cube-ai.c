/**
  ******************************************************************************
  * @file    app_x-cube-ai.c
  * @author  X-CUBE-AI C code generator
  * @brief   AI program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

#ifdef __cplusplus
 extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "app_x-cube-ai.h"
#include "main.h"
#include <stdio.h>
#include "ai_datatypes_defines.h"

/* USER CODE BEGIN includes */
#include <string.h>
/* USER CODE END includes */

/* IO buffers ----------------------------------------------------------------*/
/* Global buffer for AI input/output tensors */
AI_ALIGNED(4)
static ai_u8 in_data_s[AI_NETWORK_IN_1_SIZE_BYTES];
AI_ALIGNED(4)
static ai_u8 out_data_s[AI_NETWORK_OUT_1_SIZE_BYTES];

/* IO buffer handlers */
static ai_buffer* ai_input;
static ai_buffer* ai_output;

/* Activations buffers -------------------------------------------------------*/
AI_ALIGNED(4)
static ai_u8 data_activations[AI_NETWORK_DATA_ACTIVATIONS_SIZE];

/* AI model handle */
static ai_handle network = AI_HANDLE_NULL;

/* USER CODE BEGIN PV */
// A 2D array containing the full test suite for all 10 classes
static const float test_suite[10][9] = {
    /* Normal (Index 0) */
    {-0.69403287f, 0.66384746f, 1.13266221f, -0.64547996f, -0.64282216f, 0.46602693f, -0.52299071f, -0.79987793f, -0.69972414f},
    /* Ball_Fault_0.007 (Index 1) -> Expected Pred 8 */
    {-0.69245785f, 0.68890830f, -0.91824841f, -0.70713040f, -0.70931511f, 0.21962840f, -0.54104987f, -0.32950198f, -0.47069434f},
    /* Ball_Fault_0.014 (Index 2) */
    {-0.64146500f, 0.64554502f, -0.15779366f, -0.55279563f, -0.55397819f, 0.34560290f, -0.55427593f, -0.82190546f, -0.50939718f},
    /* Ball_Fault_0.021 (Index 3) */
    {-0.00418660f, 0.10596216f, 0.26933290f, -0.20872483f, -0.20971597f, -0.90179098f, 0.52951033f, 1.28293670f, -0.36509255f},
    /* InnerRace_0.007 (Index 4) */
    {-0.49097496f, 0.61555540f, 2.31770600f, -0.50839535f, -0.50329305f, 1.27347933f, -0.44963597f, 0.04869946f, -0.70680913f},
    /* InnerRace_0.014 (Index 5) */
    {0.08363653f, -0.24284841f, -0.22731095f, 0.69465435f, 0.69361531f, 0.14366445f, -0.46961176f, -0.93632401f, 0.43471157f},
    /* InnerRace_0.021 (Index 6) */
    {-0.86029201f, 0.83469929f, -0.12122740f, -0.89785303f, -0.89616502f, -1.70171521f, -0.61321259f, -0.96867852f, -0.75955230f},
    /* OuterRace_0.007 (Index 7) */
    {2.12259474f, -1.99231540f, -0.74656503f, 2.50730132f, 2.50814818f, 0.66909410f, 0.21345924f, 0.26539792f, 2.62697838f},
    /* OuterRace_0.014 (Index 8) */
    {-0.69732151f, 0.73084025f, -0.32671433f, -0.69068331f, -0.69177289f, 1.03967514f, -0.58767959f, -0.51436440f, -0.58395888f},
    /* OuterRace_0.021 (Index 9) */
    {1.31832640f, -1.59185225f, -0.04837809f, 0.78880924f, 0.78795768f, -1.32401147f, 2.41882445f, 1.85732146f, 0.39776247f}
};

// Array of expected prediction indices from the Python script
static const int expected_predictions[10] = {0, 8, 2, 3, 4, 5, 6, 7, 8, 9};

// Index to keep track of the current sample being tested
static int current_sample_index = 0;

// Class labels for the 10 bearing conditions
const char* class_labels[10] = {
    "Normal", "Ball_Fault_0.007", "Ball_Fault_0.014", "Ball_Fault_0.021",
    "InnerRace_0.007", "InnerRace_0.014", "InnerRace_0.021",
    "OuterRace_0.007", "OuterRace_0.014", "OuterRace_0.021"
};
/* USER CODE END PV */

/* Entry points --------------------------------------------------------------*/

void MX_X_CUBE_AI_Init(void)
{
    ai_error err;

    /* Create and initialize an instance of the model */
    const ai_handle acts[] = { data_activations };
    err = ai_network_create_and_init(&network, acts, NULL);
    if (err.type != AI_ERROR_NONE) {
      printf("AI network creation failed: error %d\r\n", err.code);
      Error_Handler();
    }

    /* Get pointers to the model's I/O buffer descriptors */
    ai_input = ai_network_inputs_get(network, NULL);
    ai_output = ai_network_outputs_get(network, NULL);

    /* Manually link our static buffers to the model's I/O descriptors */
    ai_input[0].data = AI_HANDLE_PTR(in_data_s);
    ai_output[0].data = AI_HANDLE_PTR(out_data_s);
}

void MX_X_CUBE_AI_Process(void)
{
    /* USER CODE BEGIN 6 */
    printf("\r\n======================================================\r\n");
    printf("--- Testing Sample for Class: '%s' ---\r\n", class_labels[current_sample_index]);
    printf("======================================================\r\n");


    /* 1. Copy the current test data into the AI input buffer */
    memcpy(ai_input[0].data, test_suite[current_sample_index], AI_NETWORK_IN_1_SIZE_BYTES);

    /* 2. Run inference */
    if (ai_network_run(network, ai_input, ai_output) != 1) {
        ai_error err = ai_network_get_error(network);
        printf("Error during inference: %d\r\n", err.code);
        return;
    }

    /* 3. Process the output to find the predicted class */
    float* prediction_probs = (float*)ai_output[0].data;
    int max_idx = 0;
    float max_val = -1.0f;

    for (int i = 0; i < AI_NETWORK_OUT_1_SIZE; i++) {
        if (prediction_probs[i] > max_val) {
            max_val = prediction_probs[i];
            max_idx = i;
        }
    }

    /* 4. Print the final result and verification status */
    printf("Prediction Complete!\r\n");
    printf("--> Predicted Class: %s (Index: %d)\r\n", class_labels[max_idx], max_idx);
    printf("--> Confidence: %.2f%%\r\n", max_val * 100);
    printf("--> Expected Prediction (Index): %d\r\n", expected_predictions[current_sample_index]);

    if (max_idx == expected_predictions[current_sample_index]) {
        printf("--> STATUS: ✅ Correct!\r\n");
    } else {
        printf("--> STATUS: ❌ Incorrect.\r\n");
    }

    /* 5. Move to the next sample for the next iteration */
    current_sample_index++;
    if (current_sample_index >= 10) {
        current_sample_index = 0; // Loop back to the beginning
    }

    /* 6. Toggle LED and wait before next run */
    HAL_GPIO_TogglePin(LD2_GPIO_Port, LD2_Pin);
    HAL_Delay(5000); // Wait 5 seconds
    /* USER CODE END 6 */
}

#ifdef __cplusplus
}
#endif
