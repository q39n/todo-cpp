#include "ncurses.h"
#include "cmath"
#include "string"
#include "ctime"
#include "fstream"
#include "unordered_map"
#include "vector"

#define BG 16
#define FG 17
#define GREY 18
#define HIGHLIGHT 19
#define BG_BOX 20
#define NORMAL 1
#define SELECTED 2
#define DARK_BLUE 30
#define BLUE 31

using namespace std;

vector<string> split(string text, char character) {
  vector<string> split_text;
  string temp;
  for (char letter : text) {
    if (letter == character) {
      split_text.push_back(temp);
      temp.clear();
    } else {
      temp += letter;
    }
  }
  split_text.push_back(temp);
  return split_text;
}

struct Task {
  string task;
  string date;
};

unordered_map<int, vector<Task>> read_file(string file_name) {
  unordered_map<int, vector<Task>> map;
  ifstream file(file_name.c_str());
  string text;
  while (getline(file, text)) {
    vector<string> splited_text = split(text, ',');
    string state = splited_text[0];
    string title = splited_text[1];
    string date = splited_text[2];

    int idx = (state == "todo") ? 0 : 1;
    map[idx].push_back(Task{title, date});
  }
  file.close();
  return map;
}

void draw_windows(WINDOW* todo_win, WINDOW* done_win) {
  time_t t = time(0);
  tm* now = localtime(&t);
  attron(A_BOLD);
  mvprintw(1, (COLS / 2) - 4, "%d/%d/%d", (now->tm_year) + 1900, (now->tm_mon) + 1, (now->tm_mday));
  attroff(A_BOLD);

  box(todo_win, 0, 0);
  box(done_win, 0, 0);

  wattron(todo_win, A_BOLD);
  wattron(done_win, A_BOLD);
  mvwprintw(todo_win, 0, 2, " Todo ");
  mvwprintw(done_win, 0, 2, " Done! ");
  wattroff(todo_win, A_BOLD);
  wattroff(done_win, A_BOLD);
  wrefresh(todo_win);
  wrefresh(done_win);
}

void draw_todo(WINDOW* win, int y, string task, string date, bool is_selected) {
  mvwprintw(win, y, 5, "%s", string(COLS/2 - 5, ' ').c_str());
  mvwprintw(win, y + 1, 5, "%s", string(COLS/2 - 5, ' ').c_str());
  if (is_selected) {
    wattron(win, COLOR_PAIR(SELECTED) | A_BOLD);
    mvwprintw(win, y, 2, "▍");
    mvwprintw(win, y + 1, 2, "▍");
    wattroff(win, COLOR_PAIR(SELECTED) | A_BOLD);
  } else {
    mvwprintw(win, y, 2, " ");
    mvwprintw(win, y + 1, 2, " ");
  }

  wattron(win, COLOR_PAIR(NORMAL) | A_BOLD);
  mvwprintw(win, y, 5, "%s", task.c_str());
  wattron(win, COLOR_PAIR(3) | A_NORMAL);
  mvwprintw(win, y + 1, 5, "%s", date.c_str());
  wattroff(win, COLOR_PAIR(3));
}

void draw_bar() {
  vector<vector<string>> binds = {
    {"Navigation", "h / j / k / l"},
    {"Move Task", "H / J / K / L"},
    {"Add Task", "a"},
    {"Edit Task", "e"},
    {"Delete Task", "d"},
    {"Quit", "q"}
  };
  int spacing = 0;

  attron(COLOR_PAIR(6));
  mvprintw(LINES-1, 0, "%s", string(COLS, ' ').c_str());
  for (int i=0; i<binds.size(); i++) {
    string title = binds[i][0];
    string bind = binds[i][1];
    attron(COLOR_PAIR(6));
    mvprintw(LINES-1, spacing, " %s ", title.c_str());
    spacing += title.length() + 2;
    attron(COLOR_PAIR(7));
    mvprintw(LINES-1, spacing, " %s ", bind.c_str());
    spacing += bind.length() + 2;
    attroff(COLOR_PAIR(7));
  }
}

void delete_element(unordered_map<int, vector<Task>>& map, int idx, int idx_win) {
  if (map[idx_win].size() != 0) {
    map[idx_win].erase(map[idx_win].begin() + idx);
  }
}

void add_elements(unordered_map<int, vector<Task>>& map, string title) {
  time_t t = time(0);
  tm* now = localtime(&t);
  Task task;
  task.task = title;
  int year = now->tm_year+1900;
  int month = now->tm_mon+1;
  int day = now->tm_mday;
  task.date = to_string(year)+"/"+to_string(month)+"/"+to_string(day);
  map[0].insert(map[0].begin(), task);

}

void remove_task(unordered_map<int, vector<Task>>& map, int idx, int idx_win) {
  int height = 4;
  int width = 40;
  int starty = (LINES - height) / 2;
  int startx = (COLS - width) / 2;

  WINDOW* temp_win = newwin(height, width, starty, startx);
  wbkgd(temp_win, COLOR_PAIR(4));
  init_pair(10, COLOR_WHITE, COLOR_RED);
  
  bool running = true;
  int key;
  bool btn_idx = 1;
  while (running) {
    wattron(temp_win, A_UNDERLINE);
    mvwprintw(temp_win, 0, (width/2)-5, "Delete Task");
    wattroff(temp_win, A_UNDERLINE);
    wrefresh(temp_win);
    if (btn_idx == 1) {
      wattron(temp_win,COLOR_PAIR(10));
      mvwprintw(temp_win, 2, (width*3/4)-6, " Delete ");
      wattron(temp_win, COLOR_PAIR(SELECTED));
      mvwprintw(temp_win, 2, (width*1/4), " Cancel ");
      wattroff(temp_win, COLOR_PAIR(SELECTED));
    } else {
      wattron(temp_win, COLOR_PAIR(SELECTED));
      mvwprintw(temp_win, 2, (width*3/4)-6, " Delete ");
      wattron(temp_win, A_REVERSE);
      mvwprintw(temp_win, 2, (width*1/4), " Cancel ");
      wattroff(temp_win, COLOR_PAIR(SELECTED) | A_REVERSE);
    }

    keypad(temp_win, TRUE);
    key = wgetch(temp_win);
    MEVENT event;

    
    switch (key) {
      case KEY_RIGHT:
        btn_idx = 1;
        break;
      case KEY_LEFT:
        btn_idx = 0;
        break;
      case 10:
        if (btn_idx==1) {
          delete_element(map, idx, idx_win);
        } 
        running = false;
        break;
      case 27:
        running = false;
        break;
      case KEY_MOUSE:
        break;
      default:
        break;
    }
    
  }
  curs_set(0);
  
  delwin(temp_win);
  touchwin(stdscr);
  refresh();

}

void edit_element(unordered_map<int, vector<Task>>& map, int idx, int idx_win, string new_task) {
  map[idx_win][idx].task = new_task;
}

void edit_task(unordered_map<int, vector<Task>>& map, int index, int idx_win) {
  int height = 6;
  int width = 60;
  int starty = (LINES - height) / 2;
  int startx = (COLS - width) / 2;

  string text = map[idx_win][index].task;

  WINDOW* temp_win = newwin(height, width, starty, startx);
  wbkgd(temp_win, COLOR_PAIR(4));
  
  bool running = true;
  int key;
  printf("\033[5 q");
  int idx = text.size();
  bool typing = true;
  bool btn_idx = 1;
  while (running) {
    wattron(temp_win, A_BOLD);
    wattron(temp_win, COLOR_PAIR(1));
    mvwprintw(temp_win, 2, 2, "%s", string(width-4, ' ').c_str());
    mvwprintw(temp_win, 2, 2, "%s", text.c_str());
    wattroff(temp_win, A_BOLD);
    wattroff(temp_win, COLOR_PAIR(1));
    wattron(temp_win, A_UNDERLINE);
    mvwprintw(temp_win, 0, (width/2)-4, "Edit Task");
    wattroff(temp_win, A_UNDERLINE);
    wrefresh(temp_win);
   


    if (!typing) {
      if (btn_idx == 0) {
        wattron(temp_win, A_REVERSE | COLOR_PAIR(SELECTED));
        mvwprintw(temp_win, 4, (width*1/4), " Cancel ");
        wattroff(temp_win, A_REVERSE);
        mvwprintw(temp_win, 4, (width*3/4)-7, " Edit ");
        wattroff(temp_win, COLOR_PAIR(SELECTED) | A_REVERSE);
      } else {
        wattron(temp_win, A_REVERSE | COLOR_PAIR(SELECTED));
        mvwprintw(temp_win, 4, (width*3/4)-7, " Edit ");
        wattroff(temp_win, A_REVERSE);
        mvwprintw(temp_win, 4, (width*1/4), " Cancel ");
        wattroff(temp_win, COLOR_PAIR(SELECTED) | A_REVERSE);
      }
    } else {
      wattron(temp_win, COLOR_PAIR(SELECTED));
      mvwprintw(temp_win, 4, (width*3/4)-7, " Edit ");
      mvwprintw(temp_win, 4, (width*1/4), " Cancel ");
      wattroff(temp_win, COLOR_PAIR(SELECTED));
    }

    if (typing) {
      curs_set(1); // Show cursor
      printf("\033[5 q"); // Thin vertical cursor, terminal-dependent
      fflush(stdout);
      wmove(temp_win, 2, 2+idx);
    } else {
      curs_set(0);
    }
    
    keypad(temp_win, TRUE);
    key = wgetch(temp_win);
    
    switch (key) {
      case KEY_DOWN:
        typing = false;
        break;
      case KEY_UP:
        typing = true;
        break;
      case KEY_RIGHT:
        if (typing && text.size()!=0) {
          idx++;
          if (idx <= text.size()-1) idx=text.size()-1;
        } else {
          btn_idx = 1;
        }
        break;
      case KEY_LEFT:
        if (typing) {
          if (idx > 0) idx--;
        } else {
          btn_idx = 0;
        }
        break;
      case KEY_BACKSPACE:
        if (typing && text.size() != 0) {
          idx--;
          text.pop_back();
        }
        break;
      case 10:
        if (typing && text.size()!=0) {
          edit_element(map, index, idx_win, text);
          typing = false;
          running = false;
        } else {
          if (btn_idx==1 && text.size()!=0) {
            edit_element(map, index, idx_win, text);
          } 
          typing = false;
          running = false;
        }
        break;
      case 27:
        typing = false;
        running = false;
        break;
      case KEY_MOUSE:
        break;
      default:
        if (typing) {

          text.insert(text.begin()+idx, key);
          idx++;
        }
        break;
    }
    
  }
  curs_set(0);
  
  delwin(temp_win);
  touchwin(stdscr);
  refresh();

}


void add_task(unordered_map<int, vector<Task>>& map) {
  int height = 6;
  int width = 60;
  int starty = (LINES - height) / 2;
  int startx = (COLS - width) / 2;

  string text;

  WINDOW* temp_win = newwin(height, width, starty, startx);
  wbkgd(temp_win, COLOR_PAIR(4));
  
  bool running = true;
  int key;
  printf("\033[5 q");
  int idx = 0;
  bool typing = true;
  bool btn_idx = 1;


  while (running) {
    wattron(temp_win, A_BOLD);
    wattron(temp_win, COLOR_PAIR(1));
    mvwprintw(temp_win, 2, 2, "%s", string(width-4, ' ').c_str());
    mvwprintw(temp_win, 2, 2, "%s", text.c_str());
    wattroff(temp_win, A_BOLD);
    wattroff(temp_win, COLOR_PAIR(1));
    wattron(temp_win, A_UNDERLINE);
    mvwprintw(temp_win, 0, (width/2)-4, "Add Task");
    wattroff(temp_win, A_UNDERLINE);
    wrefresh(temp_win);
    
    if (!typing) {
      if (btn_idx == 0) {
        wattron(temp_win, A_REVERSE | COLOR_PAIR(SELECTED));
        mvwprintw(temp_win, 4, (width*1/4), " Cancel ");
        wattroff(temp_win, A_REVERSE);
        mvwprintw(temp_win, 4, (width*3/4)-7, " Add ");
        wattroff(temp_win, COLOR_PAIR(SELECTED) | A_REVERSE);
      } else {
        wattron(temp_win, A_REVERSE | COLOR_PAIR(SELECTED));
        mvwprintw(temp_win, 4, (width*3/4)-7, " Add ");
        wattroff(temp_win, A_REVERSE);
        mvwprintw(temp_win, 4, (width*1/4), " Cancel ");
        wattroff(temp_win, COLOR_PAIR(SELECTED) | A_REVERSE);
      }
    } else {
      wattron(temp_win, COLOR_PAIR(SELECTED));
      mvwprintw(temp_win, 4, (width*3/4)-7, " Add ");
      mvwprintw(temp_win, 4, (width*1/4), " Cancel ");
      wattroff(temp_win, COLOR_PAIR(SELECTED));
    }

    if (typing) {
      curs_set(1); // Show cursor
      printf("\033[5 q"); // Thin vertical cursor, terminal-dependent
      fflush(stdout);
      wmove(temp_win, 2, 2+idx);
    } else {
      curs_set(0);
    }
    
    keypad(temp_win, TRUE);
    key = wgetch(temp_win);
    
    switch (key) {
      case KEY_DOWN:
        typing = false;
        break;
      case KEY_UP:
        typing = true;
        break;
      case KEY_RIGHT:
        if (typing && text.size()!=0) {
          idx++;
          if (idx <= text.size()-1) idx=text.size()-1;
        } else {
          btn_idx = 1;
        }
        break;
      case KEY_LEFT:
        if (typing) {
          if (idx > 0) idx--;
        } else {
          btn_idx = 0;
        }
        break;
      case KEY_BACKSPACE:
        if (typing && text.size() != 0) {
          idx--;
          text.pop_back();
        }
        break;
      case 10:
        if (typing && text.size()!=0) {
          add_elements(map, text);
          typing = false;
          running = false;
        } else {
          if (btn_idx==1 && text.size()!=0) {
            add_elements(map, text);
          } 
          typing = false;
          running = false;
        }
        break;
      case 27:
        typing = false;
        running = false;
        break;
      case KEY_MOUSE:
        break;
      default:
        if (typing) {

          text.insert(text.begin()+idx, key);
          idx++;
        }
        break;
    }
    
  }
  curs_set(0);
  
  delwin(temp_win);
  touchwin(stdscr);
  refresh();

}


void move_task(unordered_map<int, vector<Task>>& map, int idx, int idx_win, int target) {
  target = idx + target;
  Task temp_task = map[idx_win][idx];
  map[idx_win].erase(map[idx_win].begin()+idx);
  map[idx_win].insert(map[idx_win].begin()+target, temp_task);
} 

void write_to_file(unordered_map<int, vector<Task>>& map) {
  string file_data;
  for (int i=0; i<=1; i++) {
    for (int j=0; j<map[i].size(); j++) {
      Task t = map[i][j];
      string state = (i==0) ? "todo" : "done";
      file_data += state+","+t.task+","+t.date+"\n";
    }
  }
  ofstream file;
  file.open("todo.txt");
  
  file << file_data;
  file.close();
}

int main() {
  setlocale(LC_ALL, "");
  initscr();
  keypad(stdscr, TRUE);
  curs_set(0);
  noecho();
  start_color();


  init_color(BG, 25,55,82);
  init_color(BG_BOX, 40, 40, 60);
  init_color(FG, 1000, 1000, 1000);
  init_color(GREY, 500, 500, 500);
  init_color(HIGHLIGHT, 520, 520, 785);
  init_color(21, 35, 35, 55);
  init_color(DARK_BLUE, 50,105,164);
  init_color(BLUE, 105,149,231);

  init_pair(NORMAL, FG, BG);
  init_pair(SELECTED, HIGHLIGHT, BG);
  init_pair(3, GREY, BG);
  init_pair(4, FG, BG_BOX);
  init_pair(5, FG, 21);
  init_pair(6, COLOR_WHITE, DARK_BLUE);
  init_pair(7, COLOR_WHITE, BLUE);

  unordered_map<int, vector<Task>> map = read_file("todo.txt");

  int buffer_box = 3;
  WINDOW* todo_win = newwin(LINES - buffer_box, COLS / 2 - buffer_box - 1, buffer_box - 1, buffer_box);
  WINDOW* done_win = newwin(LINES - buffer_box, COLS / 2 - buffer_box - 1, buffer_box - 1, buffer_box + COLS / 2);

  bkgd(COLOR_PAIR(NORMAL));
  wbkgd(todo_win, COLOR_PAIR(NORMAL));
  wbkgd(done_win, COLOR_PAIR(NORMAL));

  refresh();
  int idx = 0;
  int idx_win = 0;

  int key;
  int y;
  bool running = true;
  
  while (running) {
    WINDOW* win = (idx_win == 0) ? todo_win : done_win;
    
    // Draw all tasks
    for (int i = 0; i <= map.size() - 1; i++) {
      WINDOW* current_win = (i == 0) ? todo_win : done_win;
      if (map[i].size() != 0) {
        for (int j = 0; j <= map[i].size() - 1; j++) {
          string task = map[i][j].task;
          string date = map[i][j].date;
          y = 2 + (3 * j);
          bool is_selected = (idx_win == i && idx == j);
          draw_todo(current_win, y, task, date, is_selected);;
        }
      } else {
        if (i==0) {
          wattron(current_win, COLOR_PAIR(3));
          mvwprintw(current_win, LINES/2, (COLS/4)-15, "No Todos, Press A to add one!");
          wattroff(current_win, COLOR_PAIR(3));
        } else {
          wattron(current_win, COLOR_PAIR(3));
          mvwprintw(current_win, LINES/2, (COLS/4)-12, "No completed tasks yet.");
          wattroff(current_win, COLOR_PAIR(3));
        }
      }
    }

    draw_windows(todo_win, done_win);
    draw_bar();
    wrefresh(win);

    int current_win_len = map[idx_win].size();

    key = getch();

    switch (key) {
      case 'j':
        idx++;
        if (idx >= current_win_len) idx = 0;
        break;
      case 'k':
        idx--;
        if (idx < 0) idx = current_win_len - 1;
        break;
      case 'l':
        if (map[!idx_win].size() > 0){
          idx_win = 1;
          if (idx >= map[idx_win].size()) idx = map[idx_win].size() - 1;
        }
        break;
      case 'h':
        if (map[!idx_win].size() > 0){
          idx_win = 0;
          if (idx >= map[idx_win].size()) idx = map[idx_win].size() - 1;
        }
        break;
      case 'a':
        add_task(map);
        idx = idx_win = 0;
        break;
      case 'd':
        if (map[idx_win].size() != 0) {
          remove_task(map, idx, idx_win);
          if (map[idx_win].size() == 0) {
            idx_win = !idx_win;
            idx = 0;
          }
        }

        werase(todo_win);
        werase(done_win);
        break;
      case 'J':
        if (map[idx_win].size() >= 2) {
          if (idx != map[idx_win].size()-1) {
            move_task(map, idx, idx_win, 1);
            idx++;
          } else {
            move_task(map, idx, idx_win, 0-(map[idx_win].size()-1));
            idx = 0;
          }
        }
        break;
      case 'K':
        if (map[idx_win].size() >= 2) {
          if (idx != 0) {
            move_task(map, idx, idx_win, -1);
            idx--;
          } else {
            move_task(map, idx, idx_win, map[idx_win].size()-1);
            idx = map[idx_win].size()-1;
          }
        }
        break;
      case 'L':
        if (idx_win==0) {
          Task temp_task = map[idx_win][idx];
          delete_element(map, idx, idx_win);
          map[1].insert(map[1].begin(), temp_task);
          idx = 0;
          idx_win = 1;
        }
        werase(todo_win);
        werase(done_win);
        break;
      case 'H':
        if (idx_win==1) {
          Task temp_task = map[idx_win][idx];
          delete_element(map, idx, idx_win);
          map[0].insert(map[0].begin(), temp_task);
          idx = 0;
          idx_win = 0;
        }
        werase(todo_win);
        werase(done_win);
        break;
      case 'e':
        edit_task(map, idx, idx_win);
        break;
      case 'q':
        write_to_file(map);
        running = false;
        break;
      default:
        break;
    }


    refresh();
  }

  curs_set(1);
  endwin();
  return 0;
}

