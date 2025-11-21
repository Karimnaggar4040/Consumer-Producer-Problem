CXX = g++
CXXFLAGS = -std=c++11 -g -Wall

producer:
	@$(CXX) $(CXXFLAGS) -o producer producer.cpp
consumer:
	@$(CXX) $(CXXFLAGS) -o consumer consumer.cpp

clean:
	@rm -f producer consumer