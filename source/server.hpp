// #include <vector>
// #include <cstdint>



// class Buffer {
// private:
//     std::vector<char> _buffer; //缓冲区
//     uint64_t _read_idx; //读偏移
//     uint64_t _write_idx; //写偏移
// public:
// //获取当前写入起始地址
// //获取当前读取起始地址
// //获取前沿空闲空间大小--写偏移之后的空闲空间
// //获取后沿空闲空间大小--读偏移之前的空闲空间
// //获取可读数据大小
// //将读偏移向后移动
// //将写偏移向后移动
// //确保可写空间足够(整体空闲空间够了就移动数据，否则就扩容)
// //写入数据
// //读取数据
// //清空缓冲区


// };



#include <iostream>
using namespace std;
#include <vector>
// 1. 扩容之后，迭代器已经失效了，程序虽然可以运行，但是运行结果已经不对了
int main()
{
	vector<int> v{ 1,2,3,4,5 };

	for (size_t i = 0; i < v.size(); ++i)
		cout << v[i] << " ";
	cout << endl;

	auto it = v.begin();
	cout << "扩容之前，vector的容量为: " << v.capacity() << endl;

	// 通过reserve将底层空间设置为100，目的是为了让vector的迭代器失效 
	v.reserve(100);
	cout << "扩容之后，vector的容量为: " << v.capacity() << endl;

	// 经过上述reserve之后，it迭代器肯定会失效，在vs下程序就直接崩溃了，但是linux下不会
	// 虽然可能运行，但是输出的结果是不对的

	while (it != v.end())
	{
		cout << *it << " ";
		++it;
	}
	cout << endl;
	return 0;
}