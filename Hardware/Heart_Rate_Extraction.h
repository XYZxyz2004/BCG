#ifndef HEART_RATE_EXTRACTION_H
#define HEART_RATE_EXTRACTION_H

#include <stdint.h>
#include <stdbool.h>

#define sample_rate 300.0f //采样频率 单位：Hz
#define main_rate 1.27f //BCG频谱的中心频率 单位：Hz
#define sample_duration (1.0f/sample_rate) //采样时间间隔 单位：s
#define sample_time 10.0f //总采样并处理算法周期 单位：s  
#define sample_count (int32_t)(sample_time/sample_duration) //BCG数据总数量，即一个算法周期内的采样数量

typedef struct {
    double origin_value[sample_count];//原始数据
    double modify_value_first[sample_count];//经消除趋势项后的数据
    double modify_value_second[sample_count];//经阈值处理后的数据
    double modify_value_third[sample_count];//经提取极值点后的数据
    double modify_value_fourth[sample_count];//经局部极值点提取后的数据
} BCG_signal_t;
typedef struct {
    double value;//幅值
    int32_t index;//在原始数据中的索引
} vector_t;//局部极值点向量
extern double error_sum_calculation(double *input, int n,int m, double *coefficient);
extern void gaussian_elimination(double **A, int n, double *B, double *x);
extern void fit_calculation(double *input, int n,int m,double *result);
extern void threshold_processing(double *input, int n, double threshold,double *result); 
extern void extreme_extraction(double *input, int n, double *result) ;
extern int32_t partial_extreme_extraction(double *input, int n, double *result,vector_t *_vector_t) ;
extern double differential_calculation(vector_t *_vector_t, int32_t n);
extern double heart_rate_calculation(BCG_signal_t *_BCG_signal_t) ;
#endif