#include "../../HW1/sim.h"
#include <SDL2/SDL.h>
#include <stdlib.h>

static SDL_atomic_t closing;

// simFlush from HW1 asserts if SDL_QUIT reaches its queue.
static int SDLCALL handleEvent(void *unused, SDL_Event *event) {
  (void)unused;
  if (event->type == SDL_QUIT) {
    SDL_AtomicSet(&closing, 1);
    return 0;
  }
  return 1;
}

void displayInit(void) {
  simInit();
  SDL_SetEventFilter(handleEvent, NULL);
}

void displayExit(void) {
  SDL_Quit();
}

void displayFlush(void) {
  simFlush();
  if (SDL_AtomicGet(&closing)) {
    displayExit();
    exit(EXIT_SUCCESS);
  }
}
