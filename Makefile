producer:
	g++ -o producer producer.cpp
consumer:
	g++ -o consumer consumer.cpp

clean:
	@rm producer consumer