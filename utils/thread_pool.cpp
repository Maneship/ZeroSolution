#include "thread_pool.h"
#include "../sdk/interfaces.h"
#include "../settings.h"
#include <chrono>

namespace thread_pool {

	void worker_loop() {
		while (should_run) {
			// Проверяем есть ли новые данные для обработки
			bool has_work = false;
			std::vector<entity_data_t> entities_to_process;
			c_vector local_pos;

			{
				std::lock_guard<std::mutex> lock(input_mutex);
				if (has_new_data) {
					entities_to_process = input_entities;
					local_pos = local_origin;
					has_new_data = false;
					has_work = true;
				}
			}

			if (has_work) {
				is_processing = true;

				// Обрабатываем entities
				std::vector<entity_render_data_t> results;
				results.reserve(entities_to_process.size());

				for (const auto& entity_data : entities_to_process) {
					entity_render_data_t result = {};
					result.index = entity_data.index;
					result.should_render = false;

					// Проверяем dormant
					if (!settings::visuals::esp::players::dormant && entity_data.is_dormant) {
						results.push_back(result);
						continue;
					}

					// Вычисляем distance
					result.distance = local_pos.distance_to(entity_data.abs_origin);

					// Проверяем render distance
					float alpha = std::clamp((settings::visuals::esp::players::render_distance - result.distance) / 100.f, 0.f, 1.f);
					if (alpha <= 0.0f) {
						results.push_back(result);
						continue;
					}

					result.alpha = alpha;
					result.distance_text = std::to_string((int)result.distance) + "m";

					// Копируем данные для рендеринга
					result.class_name = entity_data.class_name;
					result.should_render = true;

					results.push_back(result);
				}

				// Сохраняем результаты
				{
					std::lock_guard<std::mutex> lock(output_mutex);
					output_data = std::move(results);
					has_output = true;
				}

				is_processing = false;
			}
			else {
				// Спим немного если нет работы
				std::this_thread::sleep_for(std::chrono::microseconds(100));
			}
		}
	}

	void start() {
		if (should_run)
			return;

		should_run = true;
		worker_thread = std::thread(worker_loop);
	}

	void stop() {
		if (!should_run)
			return;

		should_run = false;
		if (worker_thread.joinable())
			worker_thread.join();
	}

	void submit_entities(const std::vector<entity_data_t>& entities, const c_vector& local_pos) {
		// Не отправляем новые данные если предыдущие еще обрабатываются
		if (is_processing)
			return;

		std::lock_guard<std::mutex> lock(input_mutex);
		input_entities = entities;
		local_origin = local_pos;
		has_new_data = true;
	}

	bool get_results(std::vector<entity_render_data_t>& out_results) {
		std::lock_guard<std::mutex> lock(output_mutex);
		if (!has_output)
			return false;

		out_results = output_data;
		has_output = false;
		return true;
	}
}
