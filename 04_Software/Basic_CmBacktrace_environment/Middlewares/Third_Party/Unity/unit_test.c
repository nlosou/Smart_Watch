#include "unity.h"



 
void setUp(void)
{
    
}
 
void tearDown(void)
{
    
}

int divide( const int a, const int b)    //被测函数
{
		if ( 0 == b )
		{
			return -1;
		}

    return a/b;
} 

void testFunc(void)
{
	TEST_ASSERT_EQUAL_INT(2, divide(2,1));//测试固定的除法功能
	
}

void testZeroCatch(void)
{
	TEST_ASSERT_EQUAL_INT(-2, divide(2,0));//测试除数"0"拦截
}


void test_unity(void)
{
	printf("\r\nUnity_Test_EC_Chip_Template\r\n");
  	UNITY_BEGIN();
	RUN_TEST(testFunc);     //执行测试1
	RUN_TEST(testZeroCatch);//执行测试2
	UNITY_END();
}


