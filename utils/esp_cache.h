#pragma once
#include <unordered_map>
#include <chrono>
#include "../sdk/source-sdk/math/vector.h"

struct cached_esp_data_t {
	box_t box;
	bool has_box;
	float distance;
	std::string distance_text;
	std::string weapon_name;
	std::string user_group;
	std::string team_name;
	std::string name;
	std::string class_name;
	float alpha;
	bool should_render;

	// Время последнего обновления
	std::chrono::steady_clock::time_point last_update;

	// Для определения нужно ли обновлять
	c_vector last_position;
	int last_health;
};

namespace esp_cache {
	inline std::unordered_map<int, cached_esp_data_t> cache;

	// Интервал обновления кэша в миллисекундах
	inline int update_interval_ms = 50; // Обновляем каждые 50ms (~20 раз в секунду)

	// Проверяет нужно ли обновить данные для entity
	inline bool should_update(int entity_index, const c_vector& current_pos, int current_health) {
		auto it = cache.find(entity_index);
		if (it == cache.end())
			return true;

		auto now = std::chrono::steady_clock::now();
		auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(now - it->second.last_update).count();

		// Обновляем если прошло достаточно времени
		if (elapsed >= update_interval_ms)
			return true;

		// Обновляем если позиция сильно изменилась (больше 10 единиц)
		float pos_delta = current_pos.distance_to(it->second.last_position);
		if (pos_delta > 10.0f)
			return true;

		// Обновляем если здоровье изменилось
		if (current_health != it->second.last_health)
			return true;

		return false;
	}

	// Получает закэшированные данные
	inline bool get(int entity_index, cached_esp_data_t& out_data) {
		auto it = cache.find(entity_index);
		if (it == cache.end())
			return false;

		out_data = it->second;
		return true;
	}

	// Сохраняет данные в кэш
	inline void set(int entity_index, const cached_esp_data_t& data, const c_vector& position, int health) {
		cached_esp_data_t cached = data;
		cached.last_update = std::chrono::steady_clock::now();
		cached.last_position = position;
		cached.last_health = health;
		cache[entity_index] = cached;
	}

	// Очищает кэш
	inline void clear() {
		cache.clear();
	}

	// Удаляет старые записи (для entities которые больше не существуют)
	inline void cleanup(int max_entity_index) {
		auto it = cache.begin();
		while (it != cache.end()) {
			if (it->first > max_entity_index) {
				it = cache.erase(it);
			} else {
				++it;
			}
		}
	}
}
