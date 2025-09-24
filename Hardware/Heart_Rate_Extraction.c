#include "Heart_Rate_Extraction.h"
#include <math.h>

BCG_signal_t BCG_signal;
vector_t x_vector[sample_count];
static int32_t x_vector_count=0;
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
//阈值处理
void threshold_processing(double *input, int n, double threshold,double *result) {
    for (int i = 0; i < n; i++) {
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
    fit_calculation(_BCG_signal_t->origin_value, sample_count, 5, _BCG_signal_t->modify_value_first);
    threshold_processing(_BCG_signal_t->modify_value_first, sample_count, 0.0f, _BCG_signal_t->modify_value_second);
    extreme_extraction(_BCG_signal_t->modify_value_second, sample_count, _BCG_signal_t->modify_value_third);
    x_vector_count=partial_extreme_extraction(_BCG_signal_t->modify_value_third, sample_count, _BCG_signal_t->modify_value_fourth, x_vector);
    double heart_rate = differential_calculation(x_vector, x_vector_count);
    return heart_rate;
}