#pragma once

namespace sim
{

// Мировые координаты в метрах (строго не в пикселях!)
struct Position
{
	float x = 0.0f;
	float y = 0.0f;
};

// Текущий вектор скорости (м/с). Отделен от Movement, чтобы системы
// поведения (бегство, поиск пищи) могли менять намерение движения,
// а система перемещения просто применяла его к Position.
struct Velocity
{
	float vx = 0.0f;
	float vy = 0.0f;
};

// Запас жизненных сил
struct Energy
{
	float current = 0.0f;
	float max = 100.0f;
};

// ============================================================================
// СПОСОБНОСТИ И ХАРАКТЕРИСТИКИ
// ============================================================================

// Параметры перемещения. Сам по себе не двигает объект, но маркирует его
// как подвижный для MovementSystem.
struct Movement
{
	float max_speed = 1.0f; // м/с
	float energy_cost_per_meter = 0.1f; // расход энергии на 1 метр пути
	float wander_timer = 0.0f;
};

// Базовый расход энергии на поддержание жизни в секунду
struct Metabolism
{
	float cost_per_second = 0.5f;
};

// Способность получать энергию извне без питания
struct Photosynthesis
{
	float gain_per_second = 2.0f;
};

// Чем этот организм может послужить другим (его "питательная ценность").
// Позволяет создавать гибриды (например, животное с фотосинтезом,
// которое всё ещё можно съесть как животное).
struct FoodSource
{
	bool is_plant_food = false; // Подходит для травоядных
	bool is_animal_food = false; // Подходит для хищников
};

enum class DietType
{
	None,
	Herbivore, // Ест растения (ищет FoodSource.is_plant_food == true)
	Carnivore // Ест животных (ищет FoodSource.is_animal_food == true, но НЕ Carnivore)
};

// Параметры питания: чем питается и как
struct Diet
{
	DietType type = DietType::None;
	float detection_radius = 5.0f; // Радиус поиска пищи (метры)
	float feeding_radius = 1.0f; // Расстояние, с которого начинается поглощение
	float consumption_rate = 10.0f; // Сколько энергии в секунду может быть передано от жертвы
};

// Способность убегать от угроз
struct Flee
{
	float danger_radius = 5.0f; // Радиус обнаружения хищника
};

// Параметры размножения
struct Reproduction
{
	float energy_threshold_ratio = 0.7f; // Порог энергии для размножения (доля от max, 0.7 = 70%)
	float cooldown_seconds = 5.0f; // Минимальное время между размножениями
	int offspring_count = 1; // Количество потомков за один акт
	float energy_transfer_ratio = 0.5f; // Доля энергии родителя, отдаваемая потомкам
	float spawn_radius = 2.0f; // Радиус появления потомков вокруг родителя
	float time_since_last = 0.0f; // Внутренний таймер (накапливает dt каждый шаг)
};

// ============================================================================
// ВИЗУАЛИЗАЦИЯ (Renderable)
// ============================================================================

enum class ShapeType
{
	Triangle, // По умолчанию для растений
	Square, // По умолчанию для животных
	Circle // Для мутантов или особых случаев
};

enum class ColorType
{
	Green, // Фотосинтез
	Yellow, // Травоядный рацион
	Red, // Хищный рацион
	Blue, // Дополнительный маркер (например, для мутантов с новыми способностями)
	Gray // Базовый / неизвестный
};

struct Renderable
{
	ShapeType shape = ShapeType::Square;
	ColorType color = ColorType::Gray;
	float size_px = 10.0f; // Размер в пикселях (по заданию макс 20x20)
	bool has_movement_indicator = false; // Хвостик или штрих для подвижных организмов
};

} // namespace sim