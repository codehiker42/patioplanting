## Patio Planting, A C++ library for linear algebra and machine learning

Patio Planting is a C++ 23 library for linear algebra, data processing, and machine learning. It aims to be a single tool that combines [NumPy](https://numpy.org/), [R DataFrame](https://www.rdocumentation.org/packages/base/versions/3.6.2/topics/data.frame) or [Pandas](https://pandas.pydata.org/), [scikit-learn](https://scikit-learn.org/stable/index.html), and [PyTorch](https://pytorch.org/). Unlike many scientific and mathematical tools, Patio Planting statically types all data types and operations by using C++ templates. It provides tailored execution for a specific environment and data, at the cost of compilation. 




### Multi-dimensional array creation



#### 1. Static type array: a domain becomes  a part of the type, along with  a memory packing option

```
pp1::Array<float, 7, 4, 5> arr_3d;

pp1::Array<int, 7, 4, 5> arr_3d_algn(pp1::AllocationType::MainMemoryAligned);

```
Since a domain itself contributes a pp1::Array type, the difference between pp1::Array <int, 4, 3> and pp1::Array<int, 3, 4> is that one compares a std::string and the other compares a std::uint32.  Compile-time optimisation becomes easier because their operations can be done at compile time. Also, a user can specify how an array's data block is allocated, which can bring runtime performance gains in multi-CPU or GPU environments. 



#### 2. Not only numeric types, but also custom data types for an Array

The following creates a 4 x 5 array of type Foo with initialisation.
```
  struct Foo {
    int a_;
    double b_;

    Foo() {}

    Foo(int a, double b) : a_(a), b_(b) {}
  };

  pp1::Array<Foo, 4, 5> custom(pp1::AllocationType::MainMemoryPacked,
                               pp1::Arguments(3, 4.5));
```
As long as a custom type provides arithmetic operator overloads, linear algebra operations can be done on custom data types. 



#### 3. NumPy equivalent, but with more C++ style

The following creates a 3x4 float array. Its arguments determine an array's dimensions at compile time.
```
auto float_array = pp1::Array(pp1::MakeMD<float>(
                     pp1::Arr(pp1::Arr(1.1, 2.5, 3.1, 4.3),
                              pp1::Arr(5.3, 6.3, 7.3, 8.1), 
                              pp1::Arr(9.1, 10.3, 11.1, 12.3))));
```

### Indexing & Slicing 

#### A template class indexing 
```
pp1::Array<int, 10, 7> a;
pp1::Array<int,  3, 2> b = a[pp1::Indices<3, 0, 9>()][pp1::Indices<4, 2>()];
```

The above array, ‘b ’, has a view of ‘a’, but with a different domain, 3 x 2. The third row of ‘a’ becomes the first row of ‘b ’, and the first row becomes the second in ‘b’. The second dimension is also rearranged. 



#### A Python-style slicing

Patio Planting aims for static typing at every detail, but this slicing could be an exception, as Python slicing style is well known and convenient. Since the comma operator, ‘:’, can’t be overloaded in C++, pp1::Slice takes a string notation whose grammar matches Python slicing. 
```
pp1::Array<int, 10, 7> a;
pp1::Array<int,  3, 7> b = a[pp1::Slice<"1:10:3">()][pp1::Slice<"::-1">()];
```


