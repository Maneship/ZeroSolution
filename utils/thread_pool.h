#pragma once
#include <thread>
#include <mutex>
#include <atomic>
#include <vector>
#include <functional>
#include <string>
#include "../sdk/source-sdk/math/vector.h"

typedef float matrix3x4_t[3][4];

// Структура для хранения данных entity для обработки в другом потоке
struct entity_data_t {
	int index;
	c_vector origin;
	c_vector abs_origin;
	int health;
	int team;
	bool is_player;
	bool is_alive;
	bool is_dormant;
	matrix3x4_t bones[128];
	bool has_bones;
	std::string class_name;
	void* weapon;
};

// Результаты обработки для одного entity
struct entity_render_data_t {
	int index;
	box_t box;
	bool has_box;
	float distance;
	std::string distance_text;
	std::string weapon_name;
	std::string user_group;
	std::string team_name;
	std::string name;
	std::string class_name;
	bool should_render;
	float alpha;
};

namespace thread_pool {
	inline std::thread worker_thread;
	inline std::atomic<bool> should_run = false;
	inline std::atomic<bool> is_processing = false;

	// Входные данные для обработки
	inline std::mutex input_mutex;
	inline std::vector<entity_data_t> input_entities;
	inline c_vector local_origin;
	inline bool has_new_data = false;

	// Выходные данные после обработки
	inline std::mutex output_mutex;
	inline std::vector<entity_render_data_t> output_data;
	inline bool has_output = false;

	void worker_loop();
	void start();
	void stop();
	void submit_entities(const std::vector<entity_data_t>& entities, const c_vector& local_pos);
	bool get_results(std::vector<entity_render_data_t>& out_results);
}
