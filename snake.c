#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <unistd.h>
#include <time.h>

#include <ncurses.h>

#define INITIAL_SNAKE_LENGTH 7
#define MAX_SNAKE_LENGTH 100


typedef struct {
  int x;
  int y;
} vector_t;

typedef enum {
  UP,
  DOWN,
  LEFT,
  RIGHT,

  STOPPED
} Direction;

typedef struct {
  vector_t position;
  Direction direction;
} entity_t;

struct snake {
  entity_t node;

  struct snake *prev;
  struct snake *next;
};

typedef struct {
  entity_t node;

  int exists;
} apple_t;

typedef struct snake snake_t;

int SCREEN_W, SCREEN_H;

static snake_t *head;
static apple_t apple = {0};

void
initialize_snake(void)
{
  head = (snake_t *)malloc(sizeof(snake_t));
  head->node.position = (vector_t){.x = SCREEN_W / 2, .y = SCREEN_H / 2};
  head->node.direction = STOPPED;
  head->prev = NULL;
  head->next = NULL;

  snake_t *p = head;
  for (int i = 1; i < INITIAL_SNAKE_LENGTH; i++) {
    snake_t *new = (snake_t *)malloc(sizeof(snake_t));
    new->node = head->node;
    p->next = new;
    new->prev = p;
    p = new;
  }
}

void
destroy_snake(void)
{ 
  snake_t *p = head;
  while (p != NULL) {
    snake_t *tmp = p->next;
    free(p);
    p = tmp;
  }
  head = NULL;
}

void
move_entity(entity_t *e)
{
  switch (e->direction) {
    case UP:
      e->position.y--;
      break;

    case DOWN:
      e->position.y++;
      break;

    case LEFT:
      e->position.x--;
      break;
    
    case RIGHT:
      e->position.x++;
      break;

    case STOPPED:
      // do nothing
      break;

    default:
      assert(0);
  }

  e->position.y = (e->position.y % SCREEN_H + SCREEN_H) % SCREEN_H;
  e->position.x = (e->position.x % SCREEN_W + SCREEN_W) % SCREEN_W;
}

void
extend_snake(void)
{
  snake_t *tail = head; 
  while (tail->next != NULL)
    tail = tail->next;

  snake_t *new_tail = (snake_t *)malloc(sizeof(snake_t));
  new_tail->next = NULL;
  new_tail->prev = tail->next;

  tail->next = new_tail;
  
  new_tail->node.direction = tail->node.direction;
  new_tail->node.position = tail->node.position;
  move_entity(&new_tail->node);
}

void
move_snake(Direction new_head_direction)
{
  entity_t old_head = head->node;

  head->node.direction = new_head_direction;
  move_entity(&head->node);

  snake_t *p = head->next;
  while (p != NULL) {
    entity_t next_old = p->node;
    p->node = old_head;
    old_head = next_old;
    p = p->next;
  }
}

int
check_collision(entity_t e1, entity_t e2)
{
  return e1.position.x == e2.position.x
         && e1.position.y == e2.position.y;
}

Direction
get_direction_input(void)
{
  //flushinp();

  int key = getch();
  Direction direction = head->node.direction;

  switch (key) {
    case KEY_UP:
    case 'w':
      if (direction != DOWN)
        direction = UP;
      break;

    case KEY_DOWN:
    case 's':
      if (direction != UP)
        direction = DOWN;
      break;

    case KEY_LEFT:
    case 'a':
      if (direction != RIGHT)
        direction = LEFT;
      break;

    case KEY_RIGHT:
    case 'd':
      if (direction != LEFT)
        direction = RIGHT;
      break;

    default:
      // do nothing
      break;
  }

  return direction;
}

vector_t
get_random_position(void)
{
  return (vector_t){.x = rand() % SCREEN_W, .y = rand() % SCREEN_H};
}

// snake's body collide with e?
int
check_body_collision(entity_t e)
{
  snake_t *body = head->next;

  while (body != NULL) {
    if (body->node.direction == STOPPED)
      return 0;
    if (check_collision(e, body->node))
      return 1;
    body = body->next;
  }

  return 0;
}

void
add_apple(void) {
  if (apple.exists)
    return;
  if (rand() < ((RAND_MAX / 10) * 9))
    return;

  entity_t temp;
  temp.direction = STOPPED;
  temp.position = get_random_position();
  while (check_body_collision(temp))
    temp.position = get_random_position();

  apple.node = temp;
  apple.exists = 1;
}

int
step_game(void)
{ 
  add_apple();

  Direction new_head_direction = get_direction_input();
  move_snake(new_head_direction);

  if (check_body_collision(head->node))
    return 1;

  if (check_collision(head->node, apple.node)) {
    extend_snake();
    apple.exists = 0;
  }

  return 0;
}

void
restart_game(void)
{
  assert(head != NULL);
  destroy_snake();
  apple.exists = 0;

  initialize_snake();
}

void
render(int game_over)
{
  clear();

  if (apple.exists)
    mvaddch(apple.node.position.y, apple.node.position.x, '@');

  snake_t *p = head->next;
  while (p != NULL) {
    mvaddch(p->node.position.y, p->node.position.x, '#');
    p = p->next;
  }
  mvaddch(head->node.position.y, head->node.position.x, 'S');

  if (game_over) {
    mvprintw(SCREEN_H / 2 - 1, SCREEN_W / 2 - 6, "  GAME OVER  ");
    mvprintw(SCREEN_H / 2    , SCREEN_W / 2 - 6, "'r' = restart");
    mvprintw(SCREEN_H / 2 + 1, SCREEN_W / 2 - 6, " 'q' = quit  ");
  }
  
  refresh();
}

int
main(void)
{
  srand(time(NULL));

  initscr();
  cbreak();
  noecho();
  keypad(stdscr, TRUE);
  nodelay(stdscr, TRUE);
  timeout(10);
  curs_set(0);
  getmaxyx(stdscr, SCREEN_H, SCREEN_W);

  initialize_snake();

  int game_over = 0;
  int key;
  for (;;) {
    render(game_over);

    if (!game_over) {
      game_over = step_game();
    } else if ((key = getch()) == 'r') {
      restart_game();
      game_over = 0;
    } else if (key == 'q') {
      break;
    }

    usleep(60000);
  }

  destroy_snake();
  endwin();

  return EXIT_SUCCESS;
}

