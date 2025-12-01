#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <random>
#include <thread>

using namespace std;

class Color {
public:
    static const string RESET;
    static const string BLACK;
    static const string WHITE;
    static const string BACKGROUND_WHITE;
    static const string BACKGROUND_BLACK;
    static const string BOLD;
};

const string Color::RESET = "\033[0m";
const string Color::BLACK = "\033[30m";
const string Color::WHITE = "\033[97m";
const string Color::BACKGROUND_WHITE = "\033[47m";
const string Color::BACKGROUND_BLACK = "\033[40m";
const string Color::BOLD = "\033[1m";

class CellularAutomaton {
private:
    vector<vector<bool>> grid;
    vector<vector<bool>> nextGrid;
    int width, height;
    int generation;

public:
    CellularAutomaton(int w, int h) : width(w), height(h), generation(0) {
        grid.resize(height, vector<bool>(width, false));
        nextGrid.resize(height, vector<bool>(width, false));
    }

    //функция для перехода через границы
    int wrapX(int x) {
        return (x + width) % width;
    }

    int wrapY(int y) {
        return (y + height) % height;
    }

    //случайная конфигурация согласно варианту
    void initializeRandom(int variant, int totalCells = 500) {
        random_device rd;
        mt19937 gen(rd());
            
        int numGroups = variant + 1;
        int movingGroups = (variant / 4) + 1;
        int cellsPerGroup = totalCells / numGroups;
        
        cout << Color::WHITE << "Создание " << numGroups << " групп, " << movingGroups << " движущихся" << Color::RESET << endl;
        cout << Color::WHITE << "Клеток в группе: " << cellsPerGroup << Color::RESET << endl;

        vector<vector<pair<int, int>>> movingPatterns = {
            // Классические планеры (Gliders)
            {{0,1}, {1,2}, {2,0}, {2,1}, {2,2}},  // Glider 1
            {{0,0}, {1,1}, {1,2}, {2,0}, {2,1}},  // Glider 2
            {{0,2}, {1,0}, {1,2}, {2,1}, {2,2}},  // Glider 3
            {{0,1}, {1,0}, {1,2}, {2,0}, {2,2}},  // Glider 4
            
            // Lightweight spaceship (LWSS)
            {{0,1}, {0,4}, {1,0}, {2,0}, {3,0}, {3,4}, {4,0}, {4,1}, {4,2}, {4,3}},
            
            // Middleweight spaceship (MWSS)
            {{0,2}, {0,5}, {1,0}, {1,6}, {2,0}, {2,6}, {3,0}, {3,1}, {3,2}, {3,3}, {3,4}, {3,5}, {4,0}, {4,4}},
            
            // Heavyweight spaceship (HWSS)
            {{0,2}, {0,6}, {1,0}, {1,7}, {2,0}, {2,7}, {3,0}, {3,1}, {3,2}, {3,3}, {3,4}, {3,5}, {3,6}, {4,0}, {4,4}, {4,5}}
        };

        vector<vector<pair<int, int>>> staticPatterns = {
            // Блоки (Blocks)
            {{0,0}, {0,1}, {1,0}, {1,1}},  // Блок 2x2
            
            // Ульи (Beehives)
            {{0,1}, {0,2}, {1,0}, {1,3}, {2,1}, {2,2}},  // Улей
            
            // Пруды (Ponds)
            {{0,1}, {0,2}, {1,0}, {1,3}, {2,0}, {2,3}, {3,1}, {3,2}},  // Пруд 4x4
            {{0,1}, {0,3}, {1,0}, {1,4}, {2,0}, {2,4}, {3,1}, {3,2}, {3,3}},  // Большой пруд
            
            // Караваи (Loaves)
            {{0,1}, {0,2}, {1,0}, {1,3}, {2,1}, {2,3}, {3,2}},  // Каравай
            
            // Лодки (Boats)
            {{0,0}, {0,1}, {1,0}, {1,2}, {2,1}},  // Лодка
            {{0,0}, {0,1}, {1,0}, {1,2}, {2,1}, {2,2}},  // Кораблик
            
            // Корабли (Ships)
            {{0,1}, {0,2}, {1,0}, {1,3}, {2,3}, {3,0}, {3,3}, {4,1}, {4,2}},  // Корабль
            
            // Рыболовный крючок (Fishhook) - устойчивый пожиратель
            {{0,0}, {0,1}, {0,2}, {1,0}, {1,3}, {2,0}, {2,3}, {3,1}, {3,2}, {4,2}, {4,3}},
            
            // Периодические мигалки (Blinkers)
            {{0,0}, {0,1}, {0,2}},  // Мигалка горизонтальная
            {{0,0}, {1,0}, {2,0}},  // Мигалка вертикальная
            
            // Дополнительные устойчивые конфигурации
            {{0,1}, {1,0}, {1,2}, {2,0}, {2,2}, {3,1}},  // Галстук-бабочка
            {{0,0}, {0,2}, {1,1}, {2,0}, {2,2}},  // Крест
            {{0,1}, {1,0}, {1,2}, {2,1}, {3,0}, {3,2}, {4,1}}  // Длинный улей
        };

        int movingUsed = 0;
        int staticUsed = 0;
        vector<pair<int, int>> placedGroups;

        for (int group = 0; group < numGroups; group++) {
            bool isMoving = (movingUsed < movingGroups);
            
            int groupX, groupY;
            bool validPosition = false;
            int attempts = 0;
            
            while (!validPosition && attempts < 500) {
                validPosition = true;
                groupX = 5 + (gen() % (width - 10));
                groupY = 5 + (gen() % (height - 10));
                
                //проверяем расстояние 3 клетки до других групп
                for (const auto& placed : placedGroups) {
                    int dx = abs(groupX - placed.first);
                    int dy = abs(groupY - placed.second);
                    if (dx <= 3 && dy <= 3) {
                        validPosition = false;
                        break;
                    }
                }
                
                //дополнительная проверка на перекрытие с существующими клетками
                if (validPosition) {
                    for (int x = max(0, groupX - 3); x <= min(width - 1, groupX + 3); x++) {
                        for (int y = max(0, groupY - 3); y <= min(height - 1, groupY + 3); y++) {
                            if (grid[y][x]) {
                                validPosition = false;
                                break;
                            }
                        }
                        if (!validPosition) break;
                    }
                }
                
                attempts++;
            }

            if (!validPosition) {
                cout << Color::WHITE << "Не удалось разместить группу " << group + 1 << Color::RESET << endl;
                continue;
            }

            placedGroups.push_back({groupX, groupY});

            vector<pair<int, int>> pattern;
            if (isMoving) {
                pattern = movingPatterns[movingUsed % movingPatterns.size()];
                movingUsed++;
                cout << Color::WHITE << "Группа " << group + 1 << ": движущаяся конфигурация" << Color::RESET << endl;
            } else {
                pattern = staticPatterns[staticUsed % staticPatterns.size()];
                staticUsed++;
                cout << Color::WHITE << "Группа " << group + 1 << ": статическая конфигурация" << Color::RESET << endl;
            }

            for (const auto& cell : pattern) {
                int x = wrapX(groupX + cell.second);
                int y = wrapY(groupY + cell.first);
                grid[y][x] = true;
            }

            int cellsToAdd = cellsPerGroup - pattern.size();
            int added = 0;
            for (int i = 0; i < cellsPerGroup * 5 && added < cellsToAdd; i++) {
                int offsetX = (gen() % 25) - 12;
                int offsetY = (gen() % 19) - 9;
                int x = wrapX(groupX + offsetX);
                int y = wrapY(groupY + offsetY);
                
                if (!grid[y][x]) {
                    grid[y][x] = true;
                    added++;
                }
            }
            
            cout << Color::WHITE << "  Размещено клеток: " << pattern.size() + added << Color::RESET << endl;
        }
        cout << Color::WHITE << "\nИтого создано: " << movingUsed << " движущихся и "
             << (numGroups - movingUsed) << " статических групп" << Color::RESET << endl;
    }
    //подсчет соседей
    int countNeighbors(int x, int y) {
        int count = 0;
        for (int dx = -1; dx <= 1; dx++) {
            for (int dy = -1; dy <= 1; dy++) {
                if (dx == 0 && dy == 0) continue;
                
                //используем переход через границы
                int nx = wrapX(x + dx);
                int ny = wrapY(y + dy);
                
                if (grid[ny][nx]) count++;
            }
        }
        return count;
    }

    //шаг эволюции
    void nextGeneration() {
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                int neighbors = countNeighbors(x, y);
                
                if (grid[y][x]) {
                    //клетка жива
                    if (neighbors < 2 || neighbors > 3) {
                        nextGrid[y][x] = false; //умирает
                    } else {
                        nextGrid[y][x] = true; //стается живой
                    }
                } else {
                    //клетка мертва
                    if (neighbors == 3) {
                        nextGrid[y][x] = true; //рождается
                    } else {
                        nextGrid[y][x] = false; //остается мертвой
                    }
                }
            }
        }
        
        swap(grid, nextGrid);
        generation++;
    }

    //подсчет живых клеток
    int countLiveCells() {
        int count = 0;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                if (grid[y][x]) count++;
            }
        }
        return count;
    }

    //очистка экрана и перемещение курсора в начало
    void clearScreen() {
        cout << "\033[2J\033[1;1H";
    }

    //графическое представление
    void display() {
        //перемещаем курсор в самое начало
        cout << "\033[1;1H";
        
        //выводим информацию с пробелами для затирания
        cout << Color::WHITE << Color::BOLD << "=== КЛЕТОЧНЫЙ АВТОМАТ ===" << Color::RESET;
        cout << "                                                              " << endl;
        
        cout << Color::WHITE << "Поколение: " << generation << " | Живых клеток: " << countLiveCells() << Color::RESET;
        cout << "                                                              " << endl;
        
        //остальной код рисования поля без изменений
        cout << Color::WHITE << "┌";
        for (int x = 0; x < width; x++) cout << "─";
        cout << "┐" << Color::RESET << endl;
        
        for (int y = 0; y < height; y++) {
            cout << Color::WHITE << "│" << Color::RESET;
            for (int x = 0; x < width; x++) {
                if (grid[y][x]) {
                    cout << Color::BACKGROUND_WHITE << Color::BLACK << "█" << Color::RESET;
                } else {
                    cout << Color::BACKGROUND_WHITE << " " << Color::RESET;
                }
            }
            cout << Color::WHITE << "│" << Color::RESET << endl;
        }
        
        cout << Color::WHITE << "└";
        for (int x = 0; x < width; x++) cout << "─";
        cout << "┘" << Color::RESET << endl;
        
        //очищаем остаток экрана
        cout << "\033[0J";
    }

    //сохранение в файл
    void saveToFile(const string& filename) {
        string fullPath = "/Users/misdghost/Desktop/celluar_automation/celluar_automation/" + filename;
        ofstream file(fullPath);
        file << width << " " << height << " " << generation << endl;
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                file << (grid[y][x] ? '1' : '0');
            }
            file << endl;
        }
        file.close();
        cout << Color::WHITE << "Сохранено в файл: " << fullPath << Color::RESET << endl;
    }

    //загрузка из файла
    void loadFromFile(const string& filename) {
        string fullPath = "/Users/misdghost/Desktop/celluar_automation/celluar_automation/" + filename;
        ifstream file(fullPath);
        if (file.is_open()) {
            file >> width >> height >> generation;
            grid.resize(height, vector<bool>(width, false));
            nextGrid.resize(height, vector<bool>(width, false));
            
            for (int y = 0; y < height; y++) {
                string line;
                file >> line;
                for (int x = 0; x < width; x++) {
                    grid[y][x] = (line[x] == '1');
                }
            }
            file.close();
            cout << Color::WHITE << "Загружено из файла: " << fullPath << Color::RESET << endl;
        } else {
            cout << Color::WHITE << "Ошибка открытия файла: " << fullPath << Color::RESET << endl;
        }
    }

    int getGeneration() const { return generation; }
};

//функция для анализа и построения графика
void analyzeAndPlot(const vector<int>& populationHistory) {
    cout << Color::WHITE << "\n=== АНАЛИЗ РЕЗУЛЬТАТОВ ===" << Color::RESET << endl;
    cout << Color::WHITE << "Поколение\tКоличество клеток" << Color::RESET << endl;
    cout << Color::WHITE << "---------------------------" << Color::RESET << endl;
    
    //выводим все поколения или меньше если симуляция завершилась раньше
    for (int i = 0; i < populationHistory.size(); i++) {
        cout << Color::WHITE << i << "\t\t" << populationHistory[i] << Color::RESET << endl;
    }
    
    cout << Color::WHITE << "\nГрафик количества клеток по поколениям:" << Color::RESET << endl;
    int maxPop = *max_element(populationHistory.begin(), populationHistory.end());
    if (maxPop > 0) {
        for (int i = 0; i < populationHistory.size(); i++) {
            int barLength = (populationHistory[i] * 50) / max(maxPop, 1);
            cout << Color::WHITE << "Поколение " << i << ": " << Color::RESET;
            for (int j = 0; j < barLength; j++) {
                cout << Color::WHITE << "█" << Color::RESET;
            }
            cout << Color::WHITE << " " << populationHistory[i] << Color::RESET << endl;
        }
    }
}

int main() {
    const int WIDTH = 150;
    const int HEIGHT = 70;
    const int MAX_GENERATIONS = 200;
    
    CellularAutomaton automaton(WIDTH, HEIGHT);
    vector<int> populationHistory;
    
    cout << Color::WHITE << Color::BOLD << "=== КЛЕТОЧНЫЙ АВТОМАТ ===" << Color::RESET << endl;
    cout << Color::WHITE << "1. Создать конфигурацию по варианту" << Color::RESET << endl;
    cout << Color::WHITE << "2. Загрузить из файла" << Color::RESET << endl;
    cout << Color::WHITE << "Выберите вариант: " << Color::RESET << endl;
    
    int choice;
    cin >> choice;
    
    if (choice == 1) {
        int variant;
        cout << Color::WHITE << "Введите номер варианта (N): " << Color::RESET;
        cin >> variant;
        
        automaton.initializeRandom(variant);
        cout << Color::WHITE << "Создана конфигурация для варианта " << variant << Color::RESET << endl;
    } else if (choice == 2) {
        string filename;
        cout << Color::WHITE << "Введите имя файла: " << Color::RESET;
        cin >> filename;
        automaton.loadFromFile(filename);
    } else {
        cout << Color::WHITE << "Неверный выбор. Создаю конфигурацию для варианта 1..." << Color::RESET << endl;
        automaton.initializeRandom(1);
    }
    
    //сохраняем начальную конфигурацию
    automaton.saveToFile("initial_config.txt");
    
    //показываем информацию о созданных группах и ждем нажатия Enter
    cout << Color::WHITE << "\nКонфигурация создана. Нажмите Enter для начала симуляции..." << Color::RESET << endl;
    
    //ожидание нажатия Enter
    cin.ignore(); //игнорируем предыдущий символ новой строки
    cin.get();    //ждем нажатия Enter
    
    //очищаем экран перед началом симуляции
    automaton.clearScreen();
    
    //основной цикл симуляции
    cout << Color::WHITE << Color::BOLD << "=== КЛЕТОЧНЫЙ АВТОМАТ ===" << Color::RESET << endl;
    cout << Color::WHITE << "Поколение: 0 | Живых клеток: " << automaton.countLiveCells() << Color::RESET << endl;
    
    //первоначальное отображение
    automaton.display();
    populationHistory.push_back(automaton.countLiveCells());
    
    for (int gen = 1; gen <= MAX_GENERATIONS; gen++) {
        this_thread::sleep_for(chrono::milliseconds(100));
        
        automaton.nextGeneration();
        populationHistory.push_back(automaton.countLiveCells());
        
        //перерисовываем поле
        automaton.display();
        
        //проверка условий остановки
        if (gen > 5) {
            bool stable = true;
            for (int i = 1; i <= 3; i++) {
                if (populationHistory[gen] != populationHistory[gen - i]) {
                    stable = false;
                    break;
                }
            }
            
            bool extinct = (automaton.countLiveCells() == 0);
            
            if (stable || extinct) {
                if (stable) cout << Color::WHITE << "Система стабилизировалась." << Color::RESET << endl;
                if (extinct) cout << Color::WHITE << "Все клетки вымерли." << Color::RESET << endl;
                break;
            }
        }
    }
    
    //сохраняем конечную конфигурацию
    automaton.saveToFile("final_config.txt");
    
    //анализ результатов
    analyzeAndPlot(populationHistory);
    
    cout << Color::WHITE << "\n=== РЕЗУЛЬТАТЫ ===" << Color::RESET << endl;
    cout << Color::WHITE << "Всего поколений: " << automaton.getGeneration() << Color::RESET << endl;
    cout << Color::WHITE << "Финальное количество клеток: " << automaton.countLiveCells() << Color::RESET << endl;
    cout << Color::WHITE << "Начальная конфигурация: /Users/misdghost/Desktop/celluar_automation/celluar_automation/initial_config.txt" << Color::RESET << endl;
    cout << Color::WHITE << "Конечная конфигурация: /Users/misdghost/Desktop/celluar_automation/celluar_automation/final_config.txt" << Color::RESET << endl;
        
    return 0;
}
