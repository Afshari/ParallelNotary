#include <pybind11/pybind11.h>

namespace py = pybind11;

PYBIND11_MODULE(parallelnotary, m)
{
    m.doc() = "ParallelNotary Python bindings";

    m.def("hello", []()
        {
            return "ParallelNotary GPU library is ready!";
        });
}