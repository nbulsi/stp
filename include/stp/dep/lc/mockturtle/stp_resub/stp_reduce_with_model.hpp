// #pragma once
// #include <iostream>
// #include <kitty/bit_operations.hpp>
// #include <kitty/print.hpp>
// #include <random>
// #include <vector>
// #include <bitset>
// #include <cstdlib>
// #include <ctime>
// #include <chrono>
// #include <cmath>
// #include <algorithm>

// const int BIT_LENGTH = 256;

// // 检查 r 的第 i 位和第 j 位是否不同
// inline bool is_diff(const kitty::dynamic_truth_table& r, int i, int j) {
//     return kitty::get_bit(r, i) != kitty::get_bit(r, j);
// }

// // 计算条件索引
// inline int compute_condition_index(int i, int j) {
//     return (i * BIT_LENGTH + j) - ((i + 1) * (i + 2)) / 2;
// }

// // 随机生成一个 256 位动态真值表
// kitty::dynamic_truth_table generate_random_tt() {
//     kitty::dynamic_truth_table bs(8);
//     for (int i = 0; i < BIT_LENGTH; ++i) {
//         if (std::rand() % 2) {
//             kitty::set_bit(bs, i);
//         }
//     }
//     return bs;
// }

// // 初始化 r_conditions
// std::bitset<BIT_LENGTH * (BIT_LENGTH - 1) / 2> initialize_conditions(const kitty::dynamic_truth_table& r) {
//     std::bitset<BIT_LENGTH * (BIT_LENGTH - 1) / 2> r_conditions;
//     for (int i = 0; i < BIT_LENGTH; ++i) {
//         for (int j = i + 1; j < BIT_LENGTH; ++j) {
//             if (is_diff(r, i, j)) {
//                 int condition_index = compute_condition_index(i, j);
//                 r_conditions[condition_index] = true;
//             }
//         }
//     }
//     return r_conditions;
// }

// // 随机选择一个未选择的真值表索引
// int select_random_index(int m, const std::vector<int>& selected_indices, std::mt19937& rng) {
//     std::uniform_int_distribution<int> dist(0, m - 1);
//     int selected_index;
//     do {
//         selected_index = dist(rng);
//     } while (std::find(selected_indices.begin(), selected_indices.end(), selected_index) != selected_indices.end());
//     return selected_index;
// }

// // 更新覆盖状态
// void update_covered_conditions(const kitty::dynamic_truth_table& r,const kitty::dynamic_truth_table& d,std::bitset<BIT_LENGTH * (BIT_LENGTH - 1) / 2>& covered_conditions) 
// {
//     for (int j = 0; j < BIT_LENGTH; ++j) {
//         for (int k = j + 1; k < BIT_LENGTH; ++k) {
//             if (is_diff(r, j, k)) {
//                 int condition_index = compute_condition_index(j, k);
//                 if (kitty::get_bit(d, j) != kitty::get_bit(d, k) && kitty::get_bit(r, j) != kitty::get_bit(r, k)) {
//                     covered_conditions[condition_index] = true;
//                 }
//             }
//         }
//     }
// }

// // 使用指数概率模型选择最小集合
// std::vector<int> find_minimum_p_with_exp_prob(const kitty::dynamic_truth_table& r, 
//                                                 const std::vector<kitty::dynamic_truth_table>& ds, 
//                                                 double alpha1 = 1,
//                                                 double alpha2 = 0,
//                                                 double beta1 = 9999999999999999999,
//                                                 double beta2 = 100) 
// {
//     int m = ds.size();
//     std::vector<int> selected_indices;
//     auto r_conditions = initialize_conditions(r);
//     std::bitset<BIT_LENGTH * (BIT_LENGTH - 1) / 2> covered_conditions;

//     std::mt19937 rng(std::random_device{}());

//     int pdx=1;
//     while (covered_conditions.count() != r_conditions.count()) 
//     {
//         int selected_index;
//         std::vector<double> probabilities(m, 0.0);
//         double total_probability = 0.0;
//         int min_covered=std::numeric_limits<int>::max();
//         std::vector<int> every_covered(m,0);

//         for (int i = 0; i < m; ++i) 
//         {
//             if (std::find(selected_indices.begin(), selected_indices.end(), i) != selected_indices.end()) 
//             {
//                 continue;
//             }

//             std::bitset<BIT_LENGTH * (BIT_LENGTH - 1) / 2> temp_covered = covered_conditions;
//             update_covered_conditions(r, ds[i], temp_covered);
//             int uncovered = r_conditions.count() - temp_covered.count();
//             if(uncovered<min_covered)
//             {
//                 min_covered=uncovered;
//             }
//             every_covered[i]=uncovered;
//         }

//         for(int i=0;i<m;++i)
//         {
//             for (int i = 0; i < m; ++i) 
//             {
//                 if (std::find(selected_indices.begin(), selected_indices.end(), i) != selected_indices.end()) 
//                 {
//                     continue;
//                 }
//                 double H=double(every_covered[i]-min_covered)/double(covered_conditions.count()-min_covered);
//                 double weight = ( alpha1*std::exp(-beta1 * H) ) + ( alpha2*std::exp(-beta2 * H) );
//                 probabilities[i] = weight;
//                 total_probability += weight;
//             }
//         }
//         //std::cout<<"round "<<pdx<<": ";pdx++;
//         //std::cout<<"probabilities=[";for(auto pri:probabilities){std::cout<<pri<<", ";}std::cout<<"]"<<std::endl;
//         std::discrete_distribution<int> dist(probabilities.begin(), probabilities.end());
//         selected_index = dist(rng);//std::cout<<"select "<<selected_index<<std::endl;
//         if (std::find(selected_indices.begin(), selected_indices.end(), selected_index) != selected_indices.end()) 
//         {
//             //std::cout<<"!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!"<<std::endl;
//         }

//         // 更新状态
//         selected_indices.push_back(selected_index);
//         update_covered_conditions(r, ds[selected_index], covered_conditions);
//     }

//     return selected_indices;

// }

// int main() {
//     std::srand(static_cast<unsigned int>(std::time(0)));

//     kitty::dynamic_truth_table r = generate_random_tt();
//     int m = 45;
//     std::vector<kitty::dynamic_truth_table> ds(m);
//     for (int i = 0; i < m; ++i) {
//         ds[i] = generate_random_tt();
//     }

//     auto start = std::chrono::high_resolution_clock::now();
//     std::vector<int> result = find_minimum_p_with_exp_prob(r, ds);
//     auto end = std::chrono::high_resolution_clock::now();

//     std::cout << "选择的 p 个数的索引是：\n";
//     for (int idx : result) {
//         std::cout << idx + 1 << " ";
//     }
//     std::cout << "\n";

//     std::chrono::duration<double> duration = end - start;
//     std::cout << "运行时间： " << std::chrono::duration_cast<std::chrono::milliseconds>(duration).count() << " ms\n";

//     return 0;
// }
