#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <string>
#include <cstdlib>  // для rand() и srand()
#include <ctime>    // для time()

using namespace sf;
using namespace std;

/*
 * Дерево и ветки (Tree & Branches)
 *    - Спрайт дерева располагается в центре экрана (TREE_X, TREE_Y).
 *    - Шесть спрайтов веток появляются слева или справа от дерева.
 *    - Ветки сдвигаются вниз, новая появляется сверху.
 *    - Позиция каждой ветки хранится в массиве branchPositions.
 *    - Функция updateBranches(seed) обновляет положения веток:
 *        * сдвигает все элементы массива на одну позицию вниз;
 *        * генерирует новую ветку в позиции 0 (LEFT, RIGHT или NONE).
 *
 * Порядок отрисовки (слои)
 *    - Фон (background)
 *    - Облако (cloud) — ЗА деревом
 *    - Ветки (branches) — ЗА деревом
 *    - Дерево (tree)
 *    - Пчела (bee) — ПЕРЕД деревом
 *    - Шкала времени, текст, счёт
 */

 // ***********
 // КОНСТАНТЫ *
 // ***********

 // Разрешение окна — в нём свёрстана вся игра
const float WIN_WIDTH = 1920.0f;
const float WIN_HEIGHT = 1080.0f;
const string GAME_TITLE = "Timber";

// Временные константы
const float GAME_DURATION_SECONDS = 10.0f;

// Очки
const int POINTS_PER_BEE = 10;
const int POINTS_PER_CHOP = 5;

// Константы для шкалы времени
const float TIME_BAR_WIDTH = 400.0f;
const float TIME_BAR_HEIGHT = 60.0f;
const float TIME_BAR_MARGIN = 20.0f;
const float TIME_LABEL_GAP = 15.0f;

// Константы для облака
const float CLOUD_SPEED_MIN = 50.0f;
const float CLOUD_SPEED_MAX = 150.0f;
const float CLOUD_START_X = -300.0f;
const float CLOUD_OFFSCREEN_RIGHT = WIN_WIDTH + 300.0f;
const int CLOUD_HEIGHT_MIN = 0;
const int CLOUD_HEIGHT_MAX = 250;
const float CLOUD_SCALE = 0.5f;

// Константы для пчелы
const float BEE_SPEED_MIN = 200.0f;
const float BEE_SPEED_MAX = 400.0f;
const float BEE_START_X = WIN_WIDTH + 100.0f;
const float BEE_OFFSCREEN_LEFT = -100.0f;
const int BEE_HEIGHT_MIN = 300;
const int BEE_HEIGHT_MAX = 700;

// Константы для дерева
const float TREE_X = 810.0f;
const float TREE_Y = 0.0f;

// Константы для веток
const int NUM_BRANCHES = 6;
const float BRANCH_LEFT_X = 610.0f;
const float BRANCH_RIGHT_X = 1330.0f;
const float BRANCH_OFFSCREEN_X = 3000.0f;
const float BRANCH_HIDDEN_X = -2000.0f;
const float BRANCH_HIDDEN_Y = -2000.0f;
const float BRANCH_HEIGHT_STEP = 150.0f;
const float BRANCH_ORIGIN_X = 220.0f;
const float BRANCH_ORIGIN_Y = 20.0f;
const float BRANCH_ROTATION_LEFT = 180.0f;
const float BRANCH_ROTATION_RIGHT = 0.0f;
const int BRANCH_RANDOM_RANGE = 5;

// Константы для шрифтов
const unsigned int MESSAGE_FONT_SIZE = WIN_HEIGHT * 0.08f;
const unsigned int SCORE_FONT_SIZE = WIN_HEIGHT * 0.06f;
const unsigned int SMALL_FONT_SIZE = WIN_HEIGHT * 0.05f;

// Позиции текста счёта
const float SCORE_TEXT_X = 20.0f;
const float SCORE_TEXT_Y = 20.0f;

// Игрок
const float PLAYER_LEFT_X = 580.0f;
const float PLAYER_RIGHT_X = 1200.0f;
const float PLAYER_Y = 720.0f;

// Топор
const float AXE_POSTION_LEFT = 700.0f;
const float AXE_POSTION_RIGHT = 1075.0f;
const float AXE_HIDDEN_X = 2000.0f;

// Бревно
const float LOG_START_X = 810.0f;
const float LOG_START_y = 660.0f;
const float LOG_SPEED_X = 5000.0f;
const float LOG_SPEED_Y = -1500.0f;
const float LOG_OFFSCREEN_LEFT = -100.0f;
const float LOG_OFFSCREEN_RIGHT = 2000.0f;

// RIP
const float RIP_START_X = 2000.0f;
const float RIP_START_Y = 860.0f;
const float RIP_DEATH_X = 810.0f;
const float RIP_DEATH_y = 760.0f;
const float PLAYER_DEATH_X = 2000.0f;
const float PLAYER_DEATH_Y = 600.0f;

// Путь аудио
const string CHOP_SOUND_PATH = "assets/sounds/chop.wav";
const string DEATH_SOUND_PATH = "assets/sounds/death.wav";
const string OUT_OF_TIME_SOUND_PATH = "assets/sounds/out_of_time.wav";

// *************
// ТИПЫ ДАННЫХ *
// *************

// ============================================================================
//  Перечисление side
// ----------------------------------------------------------------------------
//  Определяет возможные положения ветки относительно дерева:
//      LEFT  — ветка находится слева от ствола;
//      RIGHT — ветка находится справа от ствола;
//      NONE  — ветки в этой позиции нет (пропуск).
//
//  Используется в массиве branchPositions[NUM_BRANCHES], где каждый
//  элемент описывает одну «ступеньку» сверху вниз.
// ============================================================================

enum class side {
    LEFT,   // ветка слева
    RIGHT,  // ветка справа
    NONE    // ветки нет
};

// *******************
// ГЛОБАЛЬНЫЕ ДАННЫЕ *
// *******************

// Массив позиций веток (глобальный — нужен функции updateBranches)
side branchPositions[NUM_BRANCHES];

// функция для генерации случайного float в диапазоне [min, max]
float randomFloat(float min, float max)
{
    float r = rand() / (float)RAND_MAX;
    return min + r * (max - min);
}

// функция для генерации случайного int в диапазоне [min, max]
int randomInt(int min, int max)
{
    return min + (rand() % (max - min + 1));
}

// функция для центрирования текста в окне
void centerText(Text& text)
{
    FloatRect rect = text.getLocalBounds();
    text.setOrigin(
        rect.left + rect.width / 2.0f,
        rect.top + rect.height / 2.0f
    );
    text.setPosition(WIN_WIDTH / 2.0f, WIN_HEIGHT / 2.0f);
}

void updateBranches(int seed)
{

    for (int j = NUM_BRANCHES - 1; j > 0; j--) {
        branchPositions[j] = branchPositions[j - 1];
    }

    srand((int)time(0) + seed);

    // Получение числа в диапазоне [0; BRANCH_RANDOM_RANGE-1].
    // При BRANCH_RANDOM_RANGE = 5 возможные значения: 0, 1, 2, 3, 4.
    int r = (rand() % BRANCH_RANDOM_RANGE);

    // Распределение вероятностей:
    //   r == 0  →  ветка слева   (вероятность 1/5 = 20%)
    //   r == 1  →  ветка справа  (вероятность 1/5 = 20%)
    //   r >= 2  →  ветки нет     (вероятность 3/5 = 60%)
    // Такой перекос в сторону NONE делает игру более «дышащей»:
    // не каждая позиция занята, игрок успевает реагировать.

    switch (r) {
    case 0:
        branchPositions[0] = side::LEFT;
        break;
    case 1:
        branchPositions[0] = side::RIGHT;
        break;
    default:
        branchPositions[0] = side::NONE;
        break;
    }
}

int main()
{
    // ************************
    // УПРАВЛЯЮЩИЕ ПЕРЕМЕННЫЕ *
    // ************************

    srand(time(0));

    // Переменные для игры
    int playerScore = 0;
    bool paused = true;

    // Переменные для музыки
    bool deathSoundPlayed = false;
    bool outOfTimeSoundPlayed = false;

    // Переменные для рубки
    side playerSide = side::LEFT;
    bool accertInput = false;
    bool logActive = true;
    float logSpeedX = LOG_SPEED_X;
    float logSpeedY = LOG_SPEED_Y;

    // Переменные для облака
    Sprite cloudSprite;
    bool cloudActive = false;
    float cloudSpeed = 0.f;

    // Переменные для пчелы
    bool beeActive = false;
    float beeSpeed = 0.f;
    Sprite spriteBee;

    // **************************************
    // СОЗДАНИЕ ОКНА И ЗАГРУЗКА ИЗОБРАЖЕНИЙ *
    // **************************************

    // Оконный режим с фиксированным разрешением WIN_WIDTH × WIN_HEIGHT
    VideoMode vm(WIN_WIDTH, WIN_HEIGHT);
    RenderWindow window(vm, GAME_TITLE);

    // Ограничиваем частоту кадров (по желанию, можно убрать)
    window.setFramerateLimit(60);

    // Загрузка фона
    Texture textureBackground;
    textureBackground.loadFromFile("assets/graphics/background.png");

    Sprite spriteBackground;
    spriteBackground.setTexture(textureBackground);
    spriteBackground.setPosition(0, 0);
    spriteBackground.setScale(WIN_WIDTH / textureBackground.getSize().x,
        WIN_HEIGHT / textureBackground.getSize().y);

    // Загрузка дерева
    Texture textureTree;
    textureTree.loadFromFile("assets/graphics/tree.png");
    Sprite spriteTree;
    spriteTree.setTexture(textureTree);
    spriteTree.setPosition(TREE_X, TREE_Y);

    // Загрузка веток
    Texture textureBranch;
    textureBranch.loadFromFile("assets/graphics/branch.png");
    Sprite branches[NUM_BRANCHES];

    // Бревно
    Texture textureLog;
    textureLog.loadFromFile("assets/graphics/log.png");
    Sprite spriteLog;
    spriteLog.setTexture(textureLog);
    spriteLog.setPosition(LOG_START_X, LOG_START_y);

    // Инициализация веток: прячем за экраном и сбрасываем позиции
    for (int i = 0; i < NUM_BRANCHES; i++) {
        branches[i].setTexture(textureBranch);
        branches[i].setPosition(BRANCH_HIDDEN_X, BRANCH_HIDDEN_Y);
        branches[i].setOrigin(BRANCH_ORIGIN_X, BRANCH_ORIGIN_Y);
        branchPositions[i] = side::NONE;   // явная инициализация массива
    }

    // Загрузка текстуры облака
    Texture textureCloud;
    textureCloud.loadFromFile("assets/graphics/cloud.png");

    // Инициализация облака
    cloudSprite.setTexture(textureCloud);
    cloudSprite.setPosition(CLOUD_START_X, 0);
    cloudSprite.setScale(CLOUD_SCALE, CLOUD_SCALE);
    cloudActive = false;
    cloudSpeed = 0;

    // Загрузка пчелы
    Texture textureBee;
    textureBee.loadFromFile("assets/graphics/bee.png");
    spriteBee.setTexture(textureBee);
    spriteBee.setPosition(BEE_START_X, BEE_HEIGHT_MIN);

    // загрузка игкрока
    Texture texturePlayer;
    texturePlayer.loadFromFile("assets/graphics/player.png");
    Sprite spritePlayer;
    spritePlayer.setTexture(texturePlayer);
    spritePlayer.setPosition(PLAYER_LEFT_X, PLAYER_Y);

    // загрузка топорик
    Texture textureAxe;
    textureAxe.loadFromFile("assets/graphics/Axe.png");
    Sprite spriteAxe;
    spriteAxe.setTexture(textureAxe);
    spriteAxe.setPosition(AXE_POSTION_LEFT, 830);

    //RIP
    Texture textureRip;
    textureRip.loadFromFile("assets/graphics/rip.png");
    Sprite spriteRip;
    spriteRip.setTexture(textureRip);
    spriteRip.setPosition(RIP_START_X, RIP_START_Y);

    // Музыка и звуки

    SoundBuffer chopBuffer;
    chopBuffer.loadFromFile(CHOP_SOUND_PATH);
    Sound chop;
    chop.setBuffer(chopBuffer);

    SoundBuffer deathBuffer;
    deathBuffer.loadFromFile(DEATH_SOUND_PATH);
    Sound death;
    death.setBuffer(deathBuffer);

    SoundBuffer outOfTimeBuffer;
    outOfTimeBuffer.loadFromFile(OUT_OF_TIME_SOUND_PATH);
    Sound outOfTime;
    outOfTime.setBuffer(outOfTimeBuffer);

    // *****************************
    // ШКАЛА ВРЕМЕНИ (как life bar) *
    // *****************************

    float timeBarX = WIN_WIDTH - TIME_BAR_WIDTH - TIME_BAR_MARGIN;
    float timeBarY = TIME_BAR_MARGIN;

    RectangleShape timeBarBackground;
    timeBarBackground.setSize(Vector2f(TIME_BAR_WIDTH, TIME_BAR_HEIGHT));
    timeBarBackground.setFillColor(Color::Red);
    timeBarBackground.setPosition(timeBarX, timeBarY);

    RectangleShape timeBar;
    timeBar.setSize(Vector2f(TIME_BAR_WIDTH, TIME_BAR_HEIGHT));
    timeBar.setFillColor(Color::Green);
    timeBar.setPosition(timeBarX, timeBarY);

    float timeRemaining = GAME_DURATION_SECONDS;
    float timeBarWidthPerSecond = TIME_BAR_WIDTH / GAME_DURATION_SECONDS;

    // *****************
    // ТЕКСТ И ШРИФТ   *
    // *****************

    Font font;
    font.loadFromFile("assets/fonts/Play-Regular.ttf");

    Text messageText;
    messageText.setFont(font);
    messageText.setString("Press Enter to Start!");
    messageText.setCharacterSize(MESSAGE_FONT_SIZE);
    messageText.setFillColor(Color::White);

    Text scoreText;
    scoreText.setFont(font);
    scoreText.setString("Score: 0");
    scoreText.setCharacterSize(SCORE_FONT_SIZE);
    scoreText.setFillColor(Color::White);
    scoreText.setPosition(SCORE_TEXT_X, SCORE_TEXT_Y);

    Text timeLabelText;
    timeLabelText.setFont(font);
    timeLabelText.setString("Time:");
    timeLabelText.setCharacterSize(SMALL_FONT_SIZE);
    timeLabelText.setFillColor(Color::White);

    Text timerText;
    timerText.setFont(font);
    timerText.setCharacterSize(SMALL_FONT_SIZE);
    timerText.setFillColor(Color::White);

    centerText(messageText);

    FloatRect labelRect = timeLabelText.getLocalBounds();
    timeLabelText.setOrigin(
        labelRect.left + labelRect.width,
        labelRect.top + labelRect.height / 2.0f
    );
    timeLabelText.setPosition(
        timeBarX - TIME_LABEL_GAP,
        timeBarY + TIME_BAR_HEIGHT / 2.0f
    );

    // **************************
    // ИГРОВОЙ ЦИКЛ (GAME LOOP) *
    // **************************

    Clock clock;
    while (window.isOpen())
    {
        // *****************************
        // ВВОД ДАННЫХ ОТ ПОЛЬЗОВАТЕЛЯ *
        // *****************************

        Event event;
        while (window.pollEvent(event))
        {
            if (event.type == Event::Closed) window.close();
            if (Keyboard::isKeyPressed(Keyboard::Escape)) window.close();

            if (event.type == Event::KeyReleased && !paused)
            {
                accertInput = true;
                spriteAxe.setPosition(AXE_HIDDEN_X, spriteAxe.getPosition().y);
            }
        }

        if (paused && Keyboard::isKeyPressed(Keyboard::Return)) {
            paused = false;

            // Сбросить время и очки
            playerScore = 0;
            timeRemaining = GAME_DURATION_SECONDS;
            timeBar.setSize(Vector2f(TIME_BAR_WIDTH, TIME_BAR_HEIGHT));
            scoreText.setString("Score: 0");

            // Сбросить облако
            cloudActive = false;
            cloudSpeed = 0.f;
            cloudSprite.setPosition(CLOUD_START_X, 0);

            // Сбросить пчелу
            beeActive = false;
            beeSpeed = 0.f;
            spriteBee.setPosition(BEE_START_X, BEE_HEIGHT_MIN);

            // Сбросить ветки и заполнить их новыми значениями
            for (int i = 0; i < NUM_BRANCHES; i++) {
                branches[i].setPosition(BRANCH_HIDDEN_X, BRANCH_HIDDEN_Y);
                branchPositions[i] = side::NONE;
            }
            // Заполняем ветки, чтобы они сразу появились
            for (int i = 0; i < NUM_BRANCHES; i++) {
                updateBranches(i);
            }

            spritePlayer.setPosition(PLAYER_LEFT_X, PLAYER_Y);
            spriteAxe.setPosition(AXE_HIDDEN_X, spriteAxe.getPosition().y);
            spriteLog.setPosition(LOG_START_X, LOG_START_y);
            spriteRip.setPosition(RIP_START_X, RIP_START_Y);
            logActive = false;
            accertInput = true;

            deathSoundPlayed = false;
            outOfTimeSoundPlayed = false;

            messageText.setString("");
        }

        if (accertInput)
        {
            if (Keyboard::isKeyPressed(Keyboard::Right))
            {
                playerSide = side::RIGHT;
                spritePlayer.setPosition(PLAYER_RIGHT_X, PLAYER_Y);
                accertInput = false;
                chop.play(); // Один эффект на принятое действие
                playerScore += POINTS_PER_CHOP;

                timeRemaining += (2 / (float)playerScore) + 0.15f;

                spriteAxe.setPosition(AXE_POSTION_RIGHT, spriteAxe.getPosition().y);

                updateBranches(playerScore);

                spriteLog.setPosition(LOG_START_X, LOG_START_y);
                logSpeedX = -LOG_SPEED_X;
                logActive = true;

                scoreText.setString("Score: " + to_string(playerScore));
                accertInput = false;
            }
            if (Keyboard::isKeyPressed(Keyboard::Left))
            {
                playerSide = side::LEFT;
                spritePlayer.setPosition(PLAYER_LEFT_X, PLAYER_Y);
                accertInput = false;
                chop.play(); // Один эффект на принятое действие
                playerScore += POINTS_PER_CHOP;
                spriteAxe.setPosition(AXE_POSTION_LEFT, spriteAxe.getPosition().y);

                timeRemaining += (2 / (float)playerScore) + 0.15f;

                updateBranches(playerScore);
                spriteLog.setPosition(LOG_START_X, LOG_START_y);
                logSpeedX = LOG_SPEED_X;
                logActive = true;

                scoreText.setString("Score: " + to_string(playerScore));
            }
        }

        if (!paused) {
            Time dt = clock.restart();

            // Обновляем таймер
            timeRemaining -= dt.asSeconds();
            if (timeRemaining < 0.0f) timeRemaining = 0.0f;

            timeBar.setSize(Vector2f(timeBarWidthPerSecond * timeRemaining, TIME_BAR_HEIGHT));

            int secondsLeft = (int)timeRemaining + 1;
            if (timeRemaining <= 0.0f) secondsLeft = 0;
            timerText.setString(to_string(secondsLeft));

            FloatRect timerRect = timerText.getLocalBounds();
            timerText.setOrigin(
                timerRect.left + timerRect.width / 2.0f,
                timerRect.top + timerRect.height / 2.0f
            );
            timerText.setPosition(
                timeBarX + TIME_BAR_WIDTH / 2.0f,
                timeBarY + TIME_BAR_HEIGHT / 2.0f
            );

            if (timeRemaining <= 0.0f) {
                paused = true;
                messageText.setString("Out Of Time! Press Enter to Restart!");
                centerText(messageText);
                if (!outOfTimeSoundPlayed) {
                    outOfTime.play();
                    outOfTimeSoundPlayed = true;
                }
            }

            // ============= ОБНОВЛЕНИЕ ПЧЕЛЫ =============
            if (!beeActive)
            {
                beeSpeed = randomFloat(BEE_SPEED_MIN, BEE_SPEED_MAX);
                float height = randomInt(BEE_HEIGHT_MIN, BEE_HEIGHT_MAX);
                spriteBee.setPosition(BEE_START_X, height);
                beeActive = true;
            }
            else
            {
                spriteBee.setPosition(
                    spriteBee.getPosition().x - (beeSpeed * dt.asSeconds()),
                    spriteBee.getPosition().y
                );
                if (spriteBee.getPosition().x < BEE_OFFSCREEN_LEFT)
                {
                    beeActive = false;
                    playerScore += POINTS_PER_BEE;
                    scoreText.setString("Score: " + std::to_string(playerScore));
                }
            }

            // ============= ОБНОВЛЕНИЕ ОБЛАКА =============
            if (!cloudActive) {
                float height = randomInt(CLOUD_HEIGHT_MIN, CLOUD_HEIGHT_MAX);
                cloudSpeed = randomFloat(CLOUD_SPEED_MIN, CLOUD_SPEED_MAX);
                cloudSprite.setPosition(CLOUD_START_X, height);
                cloudActive = true;
            }
            else {
                float distance = cloudSpeed * dt.asSeconds();
                cloudSprite.setPosition(cloudSprite.getPosition().x + distance,
                    cloudSprite.getPosition().y);

                if (cloudSprite.getPosition().x > CLOUD_OFFSCREEN_RIGHT) {
                    cloudActive = false;
                }
            }

            // ============= ОБНОВЛЕНИЕ ВЕТОК =============
            for (int i = 0; i < NUM_BRANCHES; i++) {
                float height = i * BRANCH_HEIGHT_STEP;

                if (branchPositions[i] == side::LEFT) {
                    branches[i].setPosition(BRANCH_LEFT_X, height);
                    branches[i].setRotation(BRANCH_ROTATION_LEFT);
                }
                else if (branchPositions[i] == side::RIGHT) {
                    branches[i].setPosition(BRANCH_RIGHT_X, height);
                    branches[i].setRotation(BRANCH_ROTATION_RIGHT);
                }
                else {
                    branches[i].setPosition(BRANCH_OFFSCREEN_X, height);
                }

            }

            //  ============= ОБНОВЛЕНИЕ БРЕВНА =============
            if (logActive)
            {
                spriteLog.setPosition(
                    spriteLog.getPosition().x + (logSpeedX * dt.asSeconds()),
                    spriteLog.getPosition().y + (logSpeedY * dt.asSeconds())
                );
                if (spriteLog.getPosition().x < LOG_OFFSCREEN_LEFT ||
                    spriteLog.getPosition().y > LOG_OFFSCREEN_RIGHT)
                {
                    logActive = false;
                    spriteLog.setPosition(LOG_START_X, LOG_START_y);
                }
            }

            if (branchPositions[5] == playerSide)
            {
                paused = true;
                accertInput = false;

                spriteRip.setPosition(RIP_DEATH_X, RIP_DEATH_y);
                spritePlayer.setPosition(PLAYER_DEATH_X, PLAYER_DEATH_Y);
                spriteAxe.setPosition(AXE_HIDDEN_X, spriteAxe.getPosition().y);

                messageText.setString("SQUISGED!!");
                centerText(messageText);

                if (!deathSoundPlayed) {
                    death.play();
                    deathSoundPlayed = true;
                }
            }
        }
        else {
            clock.restart();
        }

        // *****************************
        // РЕНДЕР (ВИЗУАЛИЗАЦИЯ) СЦЕНЫ *
        // *****************************

        window.clear();

        // 1. Фон
        window.draw(spriteBackground);

        // 2. Облако — ЗА деревом (рисуется до веток и дерева)
        if (cloudActive) window.draw(cloudSprite);

        // 3. Ветки — ЗА деревом
        for (int i = 0; i < NUM_BRANCHES; i++) {
            window.draw(branches[i]);
        }

        // 4. Дерево
        window.draw(spriteTree);

        // Бревно
        window.draw(spriteLog);

        //RIP
        if (paused)
        {
            window.draw(spriteRip);
        }

        // Игрок
        window.draw(spritePlayer);
        window.draw(spriteAxe);

        // 5. Пчела — ПЕРЕД деревом
        window.draw(spriteBee);

        // 6. Интерфейс
        window.draw(timeBarBackground);
        window.draw(timeBar);

        window.draw(timeLabelText);
        window.draw(timerText);

        window.draw(scoreText);
        window.draw(messageText);

        window.display();

    }

    return 0;
}