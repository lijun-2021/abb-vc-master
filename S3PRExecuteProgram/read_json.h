#pragma once

#include "ExecutePetri.h"
#include "Process.h"

#include <algorithm>
#include <iostream>
#include <fstream>
#include <map>
#include <memory>
#include <tuple>

#include <rapidjson/document.h>
#include <rapidjson/istreamwrapper.h>


constexpr auto Place_path = "./data/test_place.json";
constexpr auto Transition_path = "./data/test_transition.json";
constexpr auto Token_path = "./data/test_workpiece.json";
constexpr auto Human_path = "./data/test_human.json";

class ExecutePetriNet;
inline void read_place_json(ExecutePetriNet& petrinet);
inline void read_trans_json(ExecutePetriNet& petrinet);
inline void read_tokens_json(ExecutePetriNet& petrinet);
inline void read_human_json(ExecutePetriNet& petrinet);
inline void build_connections(ExecutePetriNet& petrinet);
inline void validate_petrinet(ExecutePetriNet& petrinet);

inline void read_place_json(ExecutePetriNet& petrinet) {
    // 1. 打开文件
    std::ifstream ifs(Place_path);
    if (!ifs.is_open()) {
        std::cerr << "Failed to open file..." << std::endl;
        return;
    }

    // 2. 解析 JSON
    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document doc;
    doc.ParseStream(isw);

    if (doc.HasParseError() || !doc.IsArray()) {
        std::cerr << "JSON parse error or root is not array..." << std::endl;
        return;
    }

    // 3. 遍历每个 place
    for (auto& val : doc.GetArray()) {

        if (!val.IsObject()) continue;

        auto place_ptr = std::make_shared<ExecutePlace>();

        // ===== id =====
        if (!val.HasMember("id") || !val["id"].IsInt()) {
            throw std::runtime_error("Place missing id");
        }
        place_ptr->id = val["id"].GetInt();

        // ===== name =====
        if (!val.HasMember("name") || !val["name"].IsString()) {
            throw std::runtime_error("Place missing name");
        }
        place_ptr->id_str = val["name"].GetString();

        // ===== capacity =====
        if (val.HasMember("capacity") && val["capacity"].IsInt())
            place_ptr->capacity = val["capacity"].GetInt();

        // ===== is_time_place =====
        if (val.HasMember("is_time_place") && val["is_time_place"].IsBool())
            place_ptr->is_time_place = val["is_time_place"].GetBool();

        // ===== proficiency =====
        if (val.HasMember("proficiency") && val["proficiency"].IsNumber())
            place_ptr->proficiency = val["proficiency"].GetFloat();

        // ===== stage =====
        if (val.HasMember("stage") && val["stage"].IsInt())
            place_ptr->stage = val["stage"].GetInt();

        // ===== color（重点检查）=====
        if (!val.HasMember("color") || !val["color"].IsString()) {
            throw std::runtime_error(
                "Place " + place_ptr->id_str + " color error"
            );
        }

        place_ptr->color = TokenAttribute::string_to_place_color(
            val["color"].GetString()
        );

        // ===== pre_arcs =====
        if (val.HasMember("pre_arcs") && val["pre_arcs"].IsArray()) {
            for (auto& v : val["pre_arcs"].GetArray()) {
                if (v.IsString())
                    place_ptr->PreVertex_string.emplace_back(v.GetString());
            }
        }

        // ===== post_arcs =====
        if (val.HasMember("post_arcs") && val["post_arcs"].IsArray()) {
            for (auto& v : val["post_arcs"].GetArray()) {
                if (v.IsString())
                    place_ptr->PostVertex_string.emplace_back(v.GetString());
            }
        }

        // ===== 防重复 =====
        if (petrinet.Places.count(place_ptr->id_str)) {
            throw std::runtime_error(
                "Duplicate place: " + place_ptr->id_str
            );
        }

        // ===== 加入Petri网 =====
        petrinet.Places.emplace(place_ptr->id_str, place_ptr);
        place_ptr->opc_id = place_ptr->id_str.c_str();

    }
    int max_place_id = 0;
    for (auto& [name, p] : petrinet.Places) {
        max_place_id = max(max_place_id, p->id);
    }
    petrinet.Place_id.resize(max_place_id + 1);

    for (auto& [name, p] : petrinet.Places) {
        petrinet.Place_id[p->id] = p->id_str;
    }
    std::cout << "已经读取所有Place..." << std::endl;
}

inline void read_trans_json(ExecutePetriNet& petrinet) {
    // 1. 打开文件
    std::ifstream ifs(Transition_path);
    if (!ifs.is_open()) {
        std::cerr << "Failed to open file..." << std::endl;
        return;
    }

    // 2. 解析 JSON
    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document doc;
    doc.ParseStream(isw);

    if (doc.HasParseError() || !doc.IsArray()) {
        std::cerr << "Failed to parse JSON or root is not array..." << std::endl;
        return;
    }

    // 3. 遍历每个 Transition
    for (auto& val : doc.GetArray()) {

        if (!val.IsObject()) continue;

        auto trans_ptr = std::make_shared<ExecuteTransition>();

        // ===== id =====
        if (!val.HasMember("id") || !val["id"].IsInt()) {
            throw std::runtime_error("Transition missing id");
        }
        trans_ptr->id = val["id"].GetInt();

        // ===== name =====
        if (!val.HasMember("name") || !val["name"].IsString()) {
            throw std::runtime_error("Transition missing name");
        }
        trans_ptr->id_str = val["name"].GetString();

        // ===== pre_arcs =====
        if (val.HasMember("pre_arcs") && val["pre_arcs"].IsArray()) {
            for (auto& v : val["pre_arcs"].GetArray()) {
                if (v.IsString())
                    trans_ptr->PreVertex_string.emplace_back(v.GetString());
            }
        }

        // ===== post_arcs =====
        if (val.HasMember("post_arcs") && val["post_arcs"].IsArray()) {
            for (auto& v : val["post_arcs"].GetArray()) {
                if (v.IsString())
                    trans_ptr->PostVertex_string.emplace_back(v.GetString());
            }
        }

        // ===== 防重复 =====
        if (petrinet.Transitions.count(trans_ptr->id_str)) {
            throw std::runtime_error(
                "Duplicate transition: " + trans_ptr->id_str
            );
        }

        // ===== 加入Petri网 =====
        petrinet.Transitions.emplace(trans_ptr->id_str, trans_ptr);
        trans_ptr->opc_id = trans_ptr->id_str.c_str();
    }
    int max_trans_id = 0;    

    for (auto& [name, t] : petrinet.Transitions) {
        max_trans_id = max(max_trans_id, t->id);
    }
    petrinet.Transition_id.resize(max_trans_id + 1);

    for (auto& [name, t] : petrinet.Transitions) {
        petrinet.Transition_id[t->id] = t->id_str;
    }

    std::cout << "已经读取Trans..." << std::endl;
}
inline void build_connections(ExecutePetriNet& petrinet) {

    std::cout << "\n=== Transitions Loaded ===\n";
    for (auto& [k, v] : petrinet.Transitions) {
        std::cout << k << std::endl;
    }
    // ===== Place → Transition =====
    for (auto& [pname, place_ptr] : petrinet.Places) {

        for (const auto& trans_name : place_ptr->PostVertex_string) {

            if (petrinet.Transitions.count(trans_name)) {
                place_ptr->PostVertex_.push_back(
                    petrinet.Transitions[trans_name].get()
                );
            }
            else {
                std::cerr << "Error: Transition not found: "
                    << trans_name << std::endl;
            }
        }

        for (const auto& trans_name : place_ptr->PreVertex_string) {

            if (petrinet.Transitions.count(trans_name)) {
                place_ptr->PreVertex_.push_back(
                    petrinet.Transitions[trans_name].get()
                );
            }
            else {
                std::cerr << "Error: Transition not found: "
                    << trans_name << std::endl;
            }
        }
    }

    // ===== Transition → Place =====
    for (auto& [tname, trans_ptr] : petrinet.Transitions) {

        for (const auto& place_name : trans_ptr->PostVertex_string) {

            if (petrinet.Places.count(place_name)) {
                trans_ptr->PostVertex_.push_back(
                    petrinet.Places[place_name].get()
                );
            }
            else {
                std::cerr << "Error: Place not found: "
                    << place_name << std::endl;
            }
        }

        for (const auto& place_name : trans_ptr->PreVertex_string) {

            if (petrinet.Places.count(place_name)) {
                trans_ptr->PreVertex_.push_back(
                    petrinet.Places[place_name].get()
                );
            }
            else {
                std::cerr << "Error: Place not found: "
                    << place_name << std::endl;
            }
        }
    }

    std::cout << "连接构建完成（build_connections）" << std::endl;
}

inline void validate_petrinet(ExecutePetriNet& petrinet)
{
    std::cout << "开始验证 Petri 网结构..." << std::endl;

    int error_count = 0;

    // ===== 1. 检查 Place → Transition =====
    for (auto& [pname, place_ptr] : petrinet.Places) {

        for (size_t i = 0; i < place_ptr->PostVertex_string.size(); ++i) {

            const auto& name = place_ptr->PostVertex_string[i];

            if (i >= place_ptr->PostVertex_.size() || place_ptr->PostVertex_[i] == nullptr) {
                std::cerr << "错误: Place [" << pname
                    << "] 的 PostVertex 未正确连接: "
                    << name << std::endl;
                ++error_count;
            }
        }

        for (size_t i = 0; i < place_ptr->PreVertex_string.size(); ++i) {

            const auto& name = place_ptr->PreVertex_string[i];

            if (i >= place_ptr->PreVertex_.size() || place_ptr->PreVertex_[i] == nullptr) {
                std::cerr << "错误: Place [" << pname
                    << "] 的 PreVertex 未正确连接: "
                    << name << std::endl;
                ++error_count;
            }
        }
    }

    // ===== 2. 检查 Transition → Place =====
    for (auto& [tname, trans_ptr] : petrinet.Transitions) {

        for (size_t i = 0; i < trans_ptr->PostVertex_string.size(); ++i) {

            const auto& name = trans_ptr->PostVertex_string[i];

            if (i >= trans_ptr->PostVertex_.size() || trans_ptr->PostVertex_[i] == nullptr) {
                std::cerr << "错误: Transition [" << tname
                    << "] 的 PostVertex 未正确连接: "
                    << name << std::endl;
                ++error_count;
            }
        }

        for (size_t i = 0; i < trans_ptr->PreVertex_string.size(); ++i) {

            const auto& name = trans_ptr->PreVertex_string[i];

            if (i >= trans_ptr->PreVertex_.size() || trans_ptr->PreVertex_[i] == nullptr) {
                std::cerr << "错误: Transition [" << tname
                    << "] 的 PreVertex 未正确连接: "
                    << name << std::endl;
                ++error_count;
            }
        }
    }

    // ===== 3. 统计结果 =====
    if (error_count == 0) {
        std::cout << "Petri 网结构验证通过，没有发现错误！" << std::endl;
    }
    else {
        std::cout << "Petri 网存在 " << error_count << " 个错误！" << std::endl;
    }
}

inline void read_tokens_json(ExecutePetriNet& petrinet) {
    // 1. 打开文件
    std::ifstream ifs(Token_path);
    if (!ifs.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        return;
    }

    // 2. 解析 JSON
    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document doc;
    doc.ParseStream(isw);

    if (doc.HasParseError() || !doc.IsArray()) {
        std::cerr << "JSON parse error or root is not array..." << std::endl;
        return;
    }

    // 3. 遍历每个 token（workpiece）
    for (auto& val : doc.GetArray()) {

        if (!val.IsObject()) continue;

        auto workpiece_ptr = std::make_shared<Workpiece>();

        // ===== ID（数值ID）=====
        if (val.HasMember("ID") && val["ID"].IsInt())
            workpiece_ptr->numid = val["ID"].GetInt();

        // ===== nameID（字符串ID，建议作为唯一key）=====
        if (val.HasMember("nameID") && val["nameID"].IsString())
            workpiece_ptr->ID = val["nameID"].GetString();
        else
            throw std::runtime_error("Token missing nameID");

        // ===== orderID =====
        if (val.HasMember("orderID") && val["orderID"].IsString())
            workpiece_ptr->order_id = val["orderID"].GetString();

        // ===== serialID =====
        if (val.HasMember("serialID") && val["serialID"].IsString())
            workpiece_ptr->serial_id = val["serialID"].GetString();

        // ===== per_worktime =====
        if (val.HasMember("per_worktime") && val["per_worktime"].IsArray()) {
            for (auto& elem : val["per_worktime"].GetArray()) {
                if (elem.IsInt())
                    workpiece_ptr->per_worktime.push_back(elem.GetInt());
            }
        }

        // ===== 防重复 =====
        if (petrinet.workpiece.count(workpiece_ptr->ID)) {
            throw std::runtime_error(
                "Duplicate workpiece: " + workpiece_ptr->ID
            );
        }

        // ===== 加入Petri网 =====
        petrinet.workpiece.emplace(workpiece_ptr->ID, workpiece_ptr);
        petrinet.workpiece_id.push_back(workpiece_ptr);
    }

    std::cout << "已经读取Token..." << std::endl;
}
inline void read_human_json(ExecutePetriNet& petrinet) {

    // 1. 打开文件
    std::ifstream ifs(Human_path);
    if (!ifs.is_open()) {
        std::cerr << "Failed to open file" << std::endl;
        return;
    }

    // 2. 解析 JSON
    rapidjson::IStreamWrapper isw(ifs);
    rapidjson::Document doc;
    doc.ParseStream(isw);

    if (doc.HasParseError() || !doc.IsArray()) {
        std::cerr << "JSON parse error or root is not array..." << std::endl;
        return;
    }

    // 3. 遍历每个 Human
    for (auto& val : doc.GetArray()) {

        if (!val.IsObject()) continue;

        auto human_ptr = std::make_shared<Human>();

        // ===== ID =====
        if (!val.HasMember("ID") || !val["ID"].IsString()) {
            throw std::runtime_error("Human missing ID");
        }
        human_ptr->ID = val["ID"].GetString();

        // ===== proficiency =====
        if (val.HasMember("proficiency") && val["proficiency"].IsNumber())
            human_ptr->proficiency = val["proficiency"].GetFloat();

        // ===== place_name =====
        if (!val.HasMember("place_name") || !val["place_name"].IsString()) {
            throw std::runtime_error("Human missing place_name");
        }
        human_ptr->place_name = val["place_name"].GetString();

        // ===== 防重复 =====
        if (petrinet.humans.count(human_ptr->ID)) {
            throw std::runtime_error("Duplicate human: " + human_ptr->ID);
        }

        // ===== 加入Petri网 =====
        petrinet.humans.emplace(human_ptr->ID, human_ptr);

        // ===== 绑定到Place（关键逻辑）=====
        if (petrinet.Places.count(human_ptr->place_name)) {

            auto& place = petrinet.Places[human_ptr->place_name];

            place->human_id = human_ptr->ID;
            place->proficiency = human_ptr->proficiency;

        }
        else {
            std::cerr << "Place not found for human: "
                << human_ptr->place_name << std::endl;
        }
    }

    std::cout << "已经读取Human" << std::endl;
}