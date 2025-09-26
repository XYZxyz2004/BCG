#include "Heart_Rate_Extraction.h"
#include <math.h>
#include <stdio.h>

BCG_signal_t BCG_signal;
vector_t x_vector[sample_count];
static int32_t x_vector_count=0;

// 定义Daubechies 5阶小波分解滤波器系数
double db5Dec[] = 
{0.035226291882104, 0.226065106569819, 0.751133908039070, 0.333606010401916, -0.097501605583124, -0.278801076583547, 0.093587134857602, 0.214121356227345};
// 定义Daubechies 5阶小波重构滤波器系数
double db5Rec[] = 
{0.214121356227345, 0.093587134857602, -0.278801076583547, -0.097501605583124, 0.333606010401916, 0.751133908039070, 0.226065106569819, 0.035226291882104};

//误差平方和计算
double error_sum_calculation(double *input, int n,int m, double *coefficient)
{
    double error_sum=0;
    double sum=0;
    for(int i=0;i<n-1;i++)
    {
        for(int j=0;j<=m;j++)
        {
            sum+=coefficient[j]*pow((i+1),j);
        }
        error_sum+=pow(input[i]-sum,2);  
    }
    return error_sum;
}

//求解线性方程组
void gaussian_elimination(double **A, int n, double *B, double *x)
{
    for(int i=0;i<n;i++)
    {
        //找主元
        double max_element=fabs(A[i][i]);
        int max_row=i;
        for(int j=i+1;j<n;j++)
        {
            if(fabs(A[j][i])>max_element)
            {
                max_element =fabs(A[j][i]);
                max_row=j;
            }
        }
        //交换主元行和当前行
        if(max_row!=i)
        {
            for(int k=0;k<n;k++)
            {
                double temp=A[max_row][k];
                A[max_row][k]=A[i][k];
                A[i][k]=temp;
            }
            double temp=B[max_row];
            B[max_row]=B[i];
        }
        //消元
        for(int m=i+1;m<n;m++)
        {
            double factor=A[m][i]/A[i][i];
            for(int q=i;q<n;q++)
            {
                A[m][q]-=factor*A[i][q];
            }
            B[m]-=factor*B[i];
        }
    }
    //回代
    for(int i=n-1;i>=0;i--)
    {
        x[i]=B[i];
        for(int j=i+1;j<n;j++)
        {
            x[i]-=A[i][j]*x[j];
        }
        x[i]/=A[i][i];
    }
}
//多项式拟合消除趋势项
void fit_calculation(double *input, int n,int m,double *result)
{   double coefficient[m+1];
    double **A=malloc((m+1)*sizeof(double*));
    double *B=malloc((m+1)*sizeof(double));
    for(int i=0;i<(m+1);i++)
    {
        A[i]=malloc((m+1)*sizeof(double));
        for(int j=0;j<(m+1);j++)
        {
            A[i][j]=0;
        }
        B[i]=0;
    }
    for(int i=0;i<(m+1);i++)
    {
        for(int j=0;j<(m+1);j++)
        {
            for(int k=1;k<=n;k++)
            {
                A[i][j]+=pow(k,i+j);
            }
        }
        for(int k=1;k<=n;k++)
        {
        B[i]+=pow(k,i)*input[k-1];
        }
    }
    gaussian_elimination(A,m+1,B,coefficient);
    for(int i=0;i<=n-1;i++)
    {
        result[i]=0;
        for(int j=0;j<=m;j++)
        {
            result[i]+=coefficient[j]*pow((i+1),j);
        }
    }
}

//一级DWT分解函数
void dwtDec(double *signal, double *approx, double *detail, int N) {
    int i, j;
    double tempApprox[N/2];
    double tempDetail[N/2];
    // 计算近似系数
    for (i = 0; i < N/2; i++) {
        tempApprox[i] = 0;
        for (j = 0; j < 8; j++) {
            if (2*i + j < N) {
                tempApprox[i] += signal[2*i + j] * db5Dec[j];
            }
        }
    }
    // 计算细节系数
    for (i = 0; i < N/2; i++) {
        tempDetail[i] = 0;
        for (j = 0; j < 8; j++) {
            if (2*i + j + 4 < N) {
                tempDetail[i] += signal[2*i + j + 4] * db5Dec[j];
            } else {
                tempDetail[i] += signal[2*i + j + 4 - N] * db5Dec[j];
            }
        }
    }
    // 进行下采样
    for (i = 0; i < N/2; i++) {
        approx[i] = tempApprox[i];
        detail[i] = tempDetail[i];
    }
}
//多级DWT分解函数
void multiLevelDwtDec(double *signal, double *approx, double *detail, int N, int levels) {
    double tempSignal[N];
    int currentLevel = 0;
    int currentN = N;
    // 初始化临时信号数组
    memcpy(tempSignal, signal, N * sizeof(double));
    while (currentLevel < levels) {
        // 分解当前信号
        dwtDec(tempSignal, approx + currentN/2 * currentLevel, detail + currentN/2 * currentLevel, currentN);
        // 更新当前信号为近似系数
        memcpy(tempSignal, approx + currentN/2 * currentLevel, (currentN/2) * sizeof(double));
        currentN /= 2;
        currentLevel++;
    }
}
// 一级IDWT重构函数
void idwtRec(double *approx, double *detail, double *reconstructed, int N) {
    int i, j;
    double tempReconstructed[N];
    // 计算重构信号
    for (i = 0; i < N; i++) {
        tempReconstructed[i] = 0;
        for (j = 0; j < 8; j++) {
            if (i - j >= 0) {
                tempReconstructed[i] += approx[i/2] * db5Rec[j];
            }
            if (i - j - 4 >= 0) {
                tempReconstructed[i] += detail[i/2] * db5Rec[j];
            } else {
                tempReconstructed[i] += detail[i/2 + N/2 - i] * db5Rec[j];
            }
        }
    }
    // 复制重构后的信号到输出数组
    memcpy(reconstructed, tempReconstructed, N * sizeof(double));
}
// 多级IDWT重构函数
void multiLevelIdwtRec(double *approx, double *detail, double *reconstructed, int N, int levels) {
    double tempApprox[N];
    double tempDetail[N];
    double tempSignal[N];
    int currentLevel = 0;
    int currentN = N / (1 << levels); // 计算最后一级的信号长度
    // 初始化临时信号数组
    memcpy(tempSignal, approx + N/2 * (levels - 1), currentN * sizeof(double));
    while (currentLevel < levels) {
        // 复制当前级的近似系数和细节系数到临时数组
        memcpy(tempApprox, approx + N/2 * (levels - 1 - currentLevel), currentN * sizeof(double));
        memcpy(tempDetail, detail + N/2 * (levels - 1 - currentLevel), currentN * sizeof(double));
        // 重构当前信号
        idwtRec(tempApprox, tempDetail, tempSignal, currentN * 2);
        // 更新当前信号长度
        currentN *= 2;
        currentLevel++;
    }
    // 复制最终重构的信号到输出数组
    memcpy(reconstructed, tempSignal, N * sizeof(double));
}
//小波变换处理
void wavelet_processing(double *input, int n, double *result,int levels) 
{
    double approx[n];
    double detail[n];
    multiLevelDwtDec(input, approx, detail, n, levels);
    multiLevelIdwtRec(approx, detail, result, n, levels);
}
//阈值处理
void threshold_processing(double *input, int n, double threshold,double *result) 
{
    for (int i = 0; i < n; i++) 
    {
        if (input[i] > threshold) {
            result[i] = input[i];
        } else {
            result[i] = 0;
        }
    }
}
// 提取极值点的函数
void extreme_extraction(double *input, int n, double *result) {
    for (int i = 0; i < n; i++) {
        if (i>=1&&i<=n-2&&input[i] > input[i-1] && input[i] > input[i+1]) {
            result[i] = input[i];  
        } else {
            result[i] = 0;
        }
    }
}
//局部极值点的提取
int32_t partial_extreme_extraction(double *input, int n, double *result,vector_t *_vector_t) {
    int32_t d=sample_rate/main_rate;
    int32_t m=n/d;
    int32_t _vector_count=0;
    //由于m舍弃了小数位，所以需要保证分段覆盖到序列末尾，所以相当于有m+1段
    for (int i = 0; i <=m; i++) {
        double maxout=0;
        int32_t maxindex=0;
        for(int j=0;j<d;j++)
        {
            if(input[i*d+j]>maxout&&((i*d+j)<=n-1))
            {                
                maxout=input[i*d+j];
                maxindex=i*d+j;
            }
        }
        _vector_t[_vector_count].value=maxout;
        _vector_t[_vector_count].index=maxindex;
        _vector_count++;   
        for(int j=0;j<d;j++)
        {
            if((i*d+j)==maxindex)
            {
                result[i*d+j]=maxout;
            }
            else
            {
                result[i*d+j]=0;
            }
        }
    }
    return _vector_count;
}
// 局部极值点向量取差分
double differential_calculation(vector_t *_vector_t, int32_t n) {
    double difference[n - 1];
    double sum = 0;
    double average;
    // 计算一阶差分
    for (int i = 0; i < n - 1; i++) {
        difference[i] = _vector_t[i + 1].value - _vector_t[i].value;
    }
    // 对差分结果求和
    for (int i = 0; i < n - 1; i++) {
        sum += difference[i];
    }
    // 计算均值
    average = sum / (n - 1);
    return average;
}
//心率计算
double heart_rate_calculation(BCG_signal_t *_BCG_signal_t) {
    //多项式拟合消除趋势项
    fit_calculation(_BCG_signal_t->origin_value, sample_count, 5, _BCG_signal_t->modify_value_first);
    // 小波变换处理
    wavelet_processing(_BCG_signal_t->modify_value_first, sample_count, _BCG_signal_t->modify_value_second, 3);
    // 阈值处理
    threshold_processing(_BCG_signal_t->modify_value_second, sample_count, 0.0f, _BCG_signal_t->modify_value_third);
    // 提取极值点
    extreme_extraction(_BCG_signal_t->modify_value_third, sample_count, _BCG_signal_t->modify_value_fourth);
    // 局部极值点提取
    x_vector_count=partial_extreme_extraction(_BCG_signal_t->modify_value_fourth, sample_count, _BCG_signal_t->modify_value_fifth, x_vector);
    double heart_rate = differential_calculation(x_vector, x_vector_count);
    return heart_rate;
}