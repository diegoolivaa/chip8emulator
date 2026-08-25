#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL.h>

#define SCALE 10

typedef struct {
    uint8_t memory[4096];
    uint8_t V[16];
    uint16_t I;
    uint16_t PC;
    uint8_t SP;
    uint16_t stack[16];
    uint8_t delay_timer;
    uint8_t sound_timer;
    uint8_t display[64 * 32];
    uint8_t keys[16];
} Chip8;

typedef struct {
    uint16_t tipo;
    uint16_t X;
    uint16_t Y;
    uint16_t N;
    uint16_t NN;
    uint16_t NNN;
} Instruction;

uint8_t font[80] = {
    0xF0, 0x90, 0x90, 0x90, 0xF0,
    0x20, 0x60, 0x20, 0x20, 0x70,
    0xF0, 0x10, 0xF0, 0x80, 0xF0,
    0xF0, 0x10, 0xF0, 0x10, 0xF0,
    0x90, 0x90, 0xF0, 0x10, 0x10,
    0xF0, 0x80, 0xF0, 0x10, 0xF0,
    0xF0, 0x80, 0xF0, 0x90, 0xF0,
    0xF0, 0x10, 0x20, 0x40, 0x40,
    0xF0, 0x90, 0xF0, 0x90, 0xF0,
    0xF0, 0x90, 0xF0, 0x10, 0xF0,
    0xF0, 0x90, 0xF0, 0x90, 0x90,
    0xE0, 0x90, 0xE0, 0x90, 0xE0,
    0xF0, 0x80, 0x80, 0x80, 0xF0,
    0xE0, 0x90, 0x90, 0x90, 0xE0,
    0xF0, 0x80, 0xF0, 0x80, 0xF0,
    0xF0, 0x80, 0xF0, 0x80, 0x80
};

void chip8_render(Chip8 *c, SDL_Renderer *renderer) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    for (int row = 0; row < 32; row++) {
        for (int column = 0; column < 64; column++) {
            int indice = row * 64 + column;
            if (c->display[indice]) {
                SDL_Rect pixel = { column * SCALE, row * SCALE, SCALE, SCALE };
                SDL_RenderFillRect(renderer, &pixel);
            }
        }
    }
    SDL_RenderPresent(renderer);
}

int chip8_keymap(SDL_Keycode key) {
    switch (key) {
        case SDLK_1: return 0x1;
        case SDLK_2: return 0x2;
        case SDLK_3: return 0x3;
        case SDLK_4: return 0xC;
        case SDLK_q: return 0x4;
        case SDLK_w: return 0x5;
        case SDLK_e: return 0x6;
        case SDLK_r: return 0xD;
        case SDLK_a: return 0x7;
        case SDLK_s: return 0x8;
        case SDLK_d: return 0x9;
        case SDLK_f: return 0xE;
        case SDLK_z: return 0xA;
        case SDLK_x: return 0x0;
        case SDLK_c: return 0xB;
        case SDLK_v: return 0xF;
        default: return -1;
    }
}

void chip8_init(Chip8 *c) {
    c->PC = 0x200;
    c->SP = 0;
    c->I = 0;
    c->delay_timer = 0;
    c->sound_timer = 0;
    for (int i = 0; i < 4096; i++) c->memory[i] = 0;
    for (int i = 0; i < 16; i++) {
        c->V[i] = 0;
        c->stack[i] = 0;
        c->keys[i] = 0;
    }
    for (int i = 0; i < 64 * 32; i++) c->display[i] = 0;
    for (int i = 0; i < 80; i++) c->memory[0x50 + i] = font[i];
}

uint16_t chip8_fetch(Chip8 *c) {
    uint16_t opcode = (c->memory[c->PC] << 8) | c->memory[c->PC + 1];
    c->PC += 2;
    return opcode;
}

Instruction chip8_decode(uint16_t opcode) {
    Instruction ins;
    ins.tipo = (opcode & 0xF000) >> 12;
    ins.X = (opcode & 0x0F00) >> 8;
    ins.Y = (opcode & 0x00F0) >> 4;
    ins.N = opcode & 0x000F;
    ins.NN = opcode & 0x00FF;
    ins.NNN = opcode & 0x0FFF;
    return ins;
}

void chip8_execute(Chip8 *c, Instruction ins, uint16_t opcode) {
    switch (ins.tipo) {
        case 0x0:
            if (ins.NN == 0xE0) {
                for (int i = 0; i < 64 * 32; i++) c->display[i] = 0;
            } else if (ins.NN == 0xEE) {
                c->SP--;
                c->PC = c->stack[c->SP];
            }
            break;
        case 0x1:
            c->PC = ins.NNN;
            break;
        case 0x2:
            c->stack[c->SP] = c->PC;
            c->SP++;
            c->PC = ins.NNN;
            break;
        case 0x3:
            if (c->V[ins.X] == ins.NN) c->PC += 2;
            break;
        case 0x4:
            if (c->V[ins.X]!= ins.NN) c->PC += 2;
            break;
        case 0x5:
            if (c->V[ins.X] == c->V[ins.Y]) c->PC += 2;
            break;
        case 0x6:
            c->V[ins.X] = ins.NN;
            break;
        case 0x7:
            c->V[ins.X] += ins.NN;
            break;
        case 0x8:
            if (ins.N == 0x0) c->V[ins.X] = c->V[ins.Y];
            else if (ins.N == 0x1) c->V[ins.X] |= c->V[ins.Y];
            else if (ins.N == 0x2) c->V[ins.X] &= c->V[ins.Y];
            else if (ins.N == 0x3) c->V[ins.X] ^= c->V[ins.Y];
            else if (ins.N == 0x4) {
                uint16_t sum = c->V[ins.X] + c->V[ins.Y];
                c->V[0xF] = sum > 255? 1 : 0;
                c->V[ins.X] = sum & 0xFF;
            } else if (ins.N == 0x5) {
                c->V[0xF] = c->V[ins.X] >= c->V[ins.Y]? 1 : 0;
                c->V[ins.X] -= c->V[ins.Y];
            } else if (ins.N == 0x6) {
                c->V[0xF] = c->V[ins.X] & 0x1;
                c->V[ins.X] >>= 1;
            } else if (ins.N == 0x7) {
                c->V[0xF] = c->V[ins.Y] >= c->V[ins.X]? 1 : 0;
                c->V[ins.X] = c->V[ins.Y] - c->V[ins.X];
            } else if (ins.N == 0xE) {
                c->V[0xF] = (c->V[ins.X] & 0x80) >> 7;
                c->V[ins.X] <<= 1;
            }
            break;
        case 0x9:
            if (c->V[ins.X]!= c->V[ins.Y]) c->PC += 2;
            break;
        case 0xA:
            c->I = ins.NNN;
            break;
        case 0xB:
            c->PC = ins.NNN + c->V[0];
            break;
        case 0xC:
            c->V[ins.X] = (rand() & 0xFF) & ins.NN;
            break;
        case 0xD: {
            uint8_t xPos = c->V[ins.X] % 64;
            uint8_t yPos = c->V[ins.Y] % 32;
            c->V[0xF] = 0;
            for (int row = 0; row < ins.N; row++) {
                uint8_t sprite = c->memory[c->I + row];
                for (int col = 0; col < 8; col++) {
                    if (sprite & (0x80 >> col)) {
                        int px = (xPos + col) % 64;
                        int py = (yPos + row) % 32;
                        int idx = py * 64 + px;
                        if (c->display[idx]) c->V[0xF] = 1;
                        c->display[idx] ^= 1;
                    }
                }
            }
            break;
        }
        case 0xE:
            if (ins.NN == 0x9E) {
                if (c->keys[c->V[ins.X]]) c->PC += 2;
            } else if (ins.NN == 0xA1) {
                if (!c->keys[c->V[ins.X]]) c->PC += 2;
            }
            break;
        case 0xF:
            if (ins.NN == 0x07) c->V[ins.X] = c->delay_timer;
            else if (ins.NN == 0x0A) {
                bool pressed = false;
                for (int i = 0; i < 16; i++) {
                    if (c->keys[i]) {
                        c->V[ins.X] = i;
                        pressed = true;
                        break;
                    }
                }
                if (!pressed) c->PC -= 2;
            } else if (ins.NN == 0x15) c->delay_timer = c->V[ins.X];
            else if (ins.NN == 0x18) c->sound_timer = c->V[ins.X];
            else if (ins.NN == 0x1E) c->I += c->V[ins.X];
            else if (ins.NN == 0x29) c->I = 0x50 + (c->V[ins.X] * 5);
            else if (ins.NN == 0x33) {
                c->memory[c->I] = c->V[ins.X] / 100;
                c->memory[c->I + 1] = (c->V[ins.X] / 10) % 10;
                c->memory[c->I + 2] = c->V[ins.X] % 10;
            } else if (ins.NN == 0x55) {
                for (int i = 0; i <= ins.X; i++) c->memory[c->I + i] = c->V[i];
            } else if (ins.NN == 0x65) {
                for (int i = 0; i <= ins.X; i++) c->V[i] = c->memory[c->I + i];
            }
            break;
        default:
            break;
    }
}

int main(int argc, char *argv[]) {
    srand((unsigned int)time(NULL));
    Chip8 chip8;
    chip8_init(&chip8);

    FILE *file = fopen("spaceinvaders.ch8", "rb");
    if (!file) {
        printf("ERROR OPENING FILE!\n");
        return 1;
    }
    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);
    fread(&chip8.memory[0x200], 1, size, file);
    fclose(file);

    if (SDL_Init(SDL_INIT_VIDEO) < 0) return 1;

    SDL_Window *window = SDL_CreateWindow("My Chip8 Emulator!", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 64 * SCALE, 32 * SCALE, SDL_WINDOW_SHOWN);
    SDL_Renderer *renderer = SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED);

    Uint32 last_timer = SDL_GetTicks();
    bool running = true;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) running = false;
            else if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP) {
                int k = chip8_keymap(event.key.keysym.sym);
                if (k!= -1) chip8.keys[k] = (event.type == SDL_KEYDOWN)? 1 : 0;
            }
        }

        for (int i = 0; i < 8; i++) {
            uint16_t opcode = chip8_fetch(&chip8);
            Instruction ins = chip8_decode(opcode);
            chip8_execute(&chip8, ins, opcode);
        }

        if (SDL_GetTicks() - last_timer >= 16) {
            if (chip8.delay_timer > 0) chip8.delay_timer--;
            if (chip8.sound_timer > 0) chip8.sound_timer--;
            last_timer = SDL_GetTicks();
        }

        chip8_render(&chip8, renderer);
        SDL_Delay(16);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}