
#include<iostream>
#include<vector>
#include<string>
#include<unordered_map>
#include<map>
#include<memory>
#include "input.h"
#include "node.h"
#include "petri.h"
#include"MyWebsocket.h"
#include"ExecutePetri.h"
//#include"opcua.h"



using std::vector;
using std::string;
using std::map;
using std::shared_ptr;
using std::unordered_map;

int main()
{
	/* 读数据 */
	std::vector<int> m0 = readVector<int>(kInitMark);
	std::vector<int> d0 = readVector<int>(kTimePath);
	std::vector<int> goals = readVector<int>(kGoalPlace);
	std::vector<int> goal_marking = readVector<int>(kGoalMarking);
	std::vector<int> goal_vector = getGoalMark(goal_marking, goals, m0.size());
	std::vector<vector<int>> pre = readMatrix(kPrePath, m0.size());
	std::vector<vector<int>> post = readMatrix(kPostPath, m0.size());

	// Petri网模型
	PetriNet petri(m0, d0, pre, post, goal_vector, 1);
	// A*搜索
	//petri.AstarSearch();

	//auto FireTransitionSequence = petri.optimal_path;
	

	try {
		// 设置未捕获异常处理器
		std::set_terminate([]() {
			std::cerr << "Unhandled exception terminated the program" << std::endl;
			std::exit(1);
		});

		// 设置信号处理器
		std::signal(SIGSEGV, [](int signal) {
			std::cerr << "Segmentation fault detected" << std::endl;
			std::exit(1);
		});

		std::signal(SIGABRT, [](int signal) {
			std::cerr << "Abort signal detected" << std::endl;
			std::exit(1);
		});

		ExecutePetriNet *pn = new ExecutePetriNet;
		pn->optimal_path = {1,2,3,4};
		pn->execute_program();
	}
	catch (const std::exception& e) {
		std::cerr << "Fatal error: " << e.what() << std::endl;
		return 1;
	}

	return 0;
}