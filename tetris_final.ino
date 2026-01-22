/*--------------------------------------------------------------------------------------
  Includes
--------------------------------------------------------------------------------------*/
#include <DMD32_fast.h>        //

// display config
#define PANEL_HEIGHT 5
#define PANEL_WIDTH 20

// game specs
#define NUM_ROWS (PANEL_HEIGHT * 32)
#define NUM_COLS (PANEL_WIDTH * 16)
#define WORDS_IN_ROW PANEL_WIDTH/2
#define FALL_TIME 1000
#define FULL_ROW 0xFFFFFFFFUL

// block specs (each needs 32x32 grid because each square is 8x8)
#define SQUARE_SIZE 16
#define BLOCK_HEIGHT 4
#define BLOCK_WIDTH 4
#define NUM_BLOCK_TYPES 7

// button pins
#define LEFT_BUTTON 27
#define TURN_BUTTON 26
#define RIGHT_BUTTON 25

DMD dmd(PANEL_HEIGHT, PANEL_WIDTH);

uint32_t buffer[NUM_ROWS][WORDS_IN_ROW] = {0};
int gameState = 0;

// button states
int left_move =0;
int right_move = 0;
int turn_move = 0;

// counter for horizontal movement
int cycles = 0;

//Timer setup
//create a hardware timer  of ESP32
hw_timer_t * timer = NULL;

/*--------------------------------------------------------------------------------------
  Interrupt handler for Timer1 (TimerOne) driven DMD refresh scanning, this gets
  called at the period set in Timer1.initialize();
--------------------------------------------------------------------------------------*/
void IRAM_ATTR triggerScan()
{
  dmd.scanDisplayBySPI();
}

// ================= TETRIS BLOCKS =================
const uint8_t blocks[7][4][4][4] = {
  // I
  {
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,0,1,0},{0,0,1,0},{0,0,1,0}},
    {{0,0,0,0},{1,1,1,1},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{0,1,0,0},{0,1,0,0}}
  },
  // O
  {
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}}
  },
  // T
  {
    {{0,1,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{0,1,0,0},{1,1,0,0},{0,1,0,0},{0,0,0,0}}
  },
  // S
  {
    {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,0,0}},
    {{0,1,1,0},{1,1,0,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,1,0},{0,0,1,0},{0,0,0,0}}
  },
  // Z
  {
    {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}},
    {{1,1,0,0},{0,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,0,1,0},{0,1,1,0},{0,1,0,0},{0,0,0,0}}
  },
  // L
  {
    {{1,0,0,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,1,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{0,0,1,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{1,1,0,0},{0,0,0,0}}
  },
  // J
  {
    {{0,0,1,0},{1,1,1,0},{0,0,0,0},{0,0,0,0}},
    {{0,1,0,0},{0,1,0,0},{0,1,1,0},{0,0,0,0}},
    {{0,0,0,0},{1,1,1,0},{1,0,0,0},{0,0,0,0}},
    {{1,1,0,0},{0,1,0,0},{0,1,0,0},{0,0,0,0}}
  }
};

typedef struct {
  int type;
  int rot;
  int row;  // top right corner
  int col;
} Block;

// ================= BUFFER FUNCTIONS =================

void setPixel(int i, int j, bool on) {
  int c = (j +NUM_COLS) % NUM_COLS;   // wrap-around
  if (on) buffer[i][c/32] |= (1UL << (c%32));
  else buffer[i][c/32] &= ~(1UL << (c%32));
}

bool getPixel(int i, int j) {
  int c = (j +NUM_COLS) % NUM_COLS;   // wrap-around
  return (buffer[i][c/32] >> (c%32)) & 1UL;
}

void writePixel(int i, int j, bool on) {
  int c = (j +NUM_COLS) % NUM_COLS;   // wrap-around
  dmd.writePixel(i, c, GRAPHICS_NORMAL, on);
}

// ================= BLOCK FUNCTIONS =================
// all functions take top right coordinate of block

Block curr;

int counter = 0;
void newBlock() {
  curr.type = random(7);
  curr.rot = random(4);
  curr.row = 0;
  curr.col = random(NUM_COLS / SQUARE_SIZE);
  // curr.pattern = blocks[curr.type][curr.rot];
}

/* returns: if new block was successful (no collision) */
void drawBlock() {
  for (int i = 0; i < BLOCK_HEIGHT; i++) {
    for (int j = 0; j < BLOCK_WIDTH; j++) {
      if (blocks[curr.type][curr.rot][i][j]) {
        setSquare(curr.row+i, curr.col+j, true);
        // dmd.writePixel(curr.row+i, curr.col+j, GRAPHICS_NORMAL, 1);
      }
    }
  }
}

void clearBlock() {
  for (int i = 0; i < BLOCK_HEIGHT; i++) {
    for (int j = 0; j < BLOCK_WIDTH; j++) {
      if (blocks[curr.type][curr.rot][i][j]) {
        setSquare(curr.row+i, curr.col+j, false);
        // setPixel(curr.row+i, curr.col+j, false);
        // dmd.writePixel(curr.row+i, curr.col+j, GRAPHICS_NORMAL, 0);
      }
    }
  }
}

void setSquare(int r, int c, bool on) {
  for (int i = 0; i < SQUARE_SIZE; i++) {
    for (int j = 0; j < SQUARE_SIZE; j++) {
      setPixel(r*SQUARE_SIZE + i, c*SQUARE_SIZE + j, on);
      writePixel(r*SQUARE_SIZE + i, c*SQUARE_SIZE + j, on);
    }
  }
}

bool emptySquare(int r, int c) {
  for (int i = 0; i < SQUARE_SIZE; i++) {
      for (int j = 0; j < SQUARE_SIZE; j++) {
        int si = r*SQUARE_SIZE + i;
        int sj = c*SQUARE_SIZE + j;
        if  (si < 0 || si >= NUM_ROWS)
          return false;
        if (getPixel(si, sj))
          return false;
      }
  }
  return true;
}

bool collision() {
  for (int i = 0; i < BLOCK_HEIGHT; i++) {
    for (int j = 0; j < BLOCK_WIDTH; j++) {
      // attempting to draw a pixel out of bounds or where a pixel already exists
      if (blocks[curr.type][curr.rot][i][j]) {
        if (!emptySquare(curr.row+i, curr.col+j))
          return true;
      }
    }
  }
  return false;
}

// ============== ROW CLEARING LOGIC ===============

bool fullRow(int row) {
  for (int col = 0; col < (NUM_COLS/SQUARE_SIZE); col++) {
    if (emptySquare(row, col)) 
      return false;
  }
  return true;
}

void clearRow(int row) {
  // clear every square in that column
  for (int col = 0; col < (NUM_COLS/SQUARE_SIZE); col++) {
    setSquare(row, col, false);
  }
}

void shiftRows(int rowCleared) {
  // Shift pixel rows, not logical rows
  for (int pixelRow = rowCleared * SQUARE_SIZE - 1; pixelRow >= 0; pixelRow--) {
    for (int w = 0; w < WORDS_IN_ROW; w++) {
      buffer[pixelRow + SQUARE_SIZE][w] = buffer[pixelRow][w];
    }
  }
  
  // Clear top SQUARE_SIZE pixel rows
  for (int i = 0; i < SQUARE_SIZE; i++) {
    for (int w = 0; w < WORDS_IN_ROW; w++) {
      buffer[i][w] = 0;
    }
  }
}

/*--------------------------------------------------------------------------------------
  Setup
--------------------------------------------------------------------------------------*/
void setup(void)
{

// return the clock speed of the CPU
  uint8_t cpuClock = ESP.getCpuFreqMHz();
  
  // Use 1st timer of 4 
  // devide cpu clock speed on its speed value by MHz to get 1us for each signal  of the timer
  timer = timerBegin(0, cpuClock, true);
  // Attach triggerScan function to our timer 
  timerAttachInterrupt(timer, &triggerScan, true);
  // Set alarm to call triggerScan function  
  // Repeat the alarm (third parameter) 
  timerAlarmWrite(timer, 1700, true);

  // Start an alarm 
  timerAlarmEnable(timer);

  //clear/init the DMD pixels held in RAM
  dmd.clearScreen( true );   //true is normal (all pixels off), false is negative (all pixels on)
  randomSeed(analogRead(0));

  // start console
  //Serial.begin(115200);

  DMD_setBrightnessPercent(10);

  // start buttons
  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);
  pinMode(TURN_BUTTON, INPUT_PULLUP);

  // create first block
  newBlock();
}

/*--------------------------------------------------------------------------------------
  Main loop
--------------------------------------------------------------------------------------*/
void loop() {
  if (gameState ==0){
    // curr is in a valid state, draw at current position
    drawBlock();
    delay(FALL_TIME/10);
    clearBlock();

    // check button states
    left_move = (digitalRead(LEFT_BUTTON)==LOW);
    right_move = (digitalRead(RIGHT_BUTTON)==LOW);
    turn_move = (digitalRead(TURN_BUTTON)==LOW);

    // try to move or rotate
    if (left_move){
      curr.col++;
      if (collision()){
        curr.col--;
      }
    } 
    else if (right_move){
      curr.col--;
      if (collision()){
        curr.col++;
      }
    }
    else if (turn_move){
      curr.rot = (curr.rot + 1) % 4;
      if (collision()){
        curr.rot = (curr.rot - 1) % 4;
      }
    }
    cycles++;
    
    if (cycles == 10) {
      // Try to move down
      cycles = 0;
      curr.row++;
      // Check if next position collides
      if (collision()) {
        curr.row--;  // Move back
        drawBlock(); // Redraw at landed position
        
        // check if any of block's rows are full
        bool rerender = false;
        for (int i = 0; i < BLOCK_HEIGHT; i++) {
          bool rowOn = false;
          for (int j = 0; j < BLOCK_WIDTH; j++) {
            if (blocks[curr.type][curr.rot][i][j])
              rowOn = true;
          }

          if (rowOn) {
            if (fullRow(curr.row+i)) {
              clearRow(curr.row+i);
              shiftRows(curr.row+i);
              rerender = true;
            }
          }
        }
        if (rerender) {
          renderFullFrame();
        }
        
        newBlock();

        // game over if spawned in collision
        if (collision()) {
          gameState = 1;
        }
      }
    }
  }

  // game stops if lose state
  if (gameState == 1) {
    return;
  }
}


// same logic as slave
void renderFullFrame() {
  dmd.clearScreen(true);

  for (int x = 0; x < NUM_ROWS; x++) {
    for (int y = 0; y < NUM_COLS; y++) {
      if ((buffer[x][y/32] >> (y%32)) & 1UL) {
        dmd.writePixel(x, y, GRAPHICS_NORMAL, 1);
      } 
    }
  }
}


