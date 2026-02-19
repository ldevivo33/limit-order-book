#Limit Order Book
#of many stocks
#Handle inputs from users cleanly

#add_order
#cancel_order
#execute_order
import heapq,time

class Order():
    def __init__(self, ticker, side, quantity, price, number_order):
        self.id = number_order
        self.status = True
        self.time = time.time()
        self.ticker = ticker
        self.side = side
        self.quantity = quantity
        self.price = price

class LimitOrderBook():
    def __init__(self):
        #the main ds is a hash of heaps <str ticker : heap bids, heap asks>
        self.book = {}
        self.id_to_obj = {}
        self.number_orders = 0
    def add_order(self, ticker, side, quantity, price):
        new_order = Order(ticker,side,quantity,price, self.number_orders)
        self.number_orders += 1
        
        #didnt have this in interview but needed it! 
        self.id_to_obj[new_order.id] = new_order

        if ticker not in self.book:
            self.book[ticker] = [[],[]]

        if side == 'buy':
            heapq.heappush(self.book[ticker][0], (-price, new_order.time,new_order))
        
        elif side == 'sell':
            heapq.heappush(self.book[ticker][1], (price, new_order.time,new_order))

        else:
            raise ValueError('INCORRECT SIDE')
        
        return new_order.id 

    def cancel_order(self, order_id):
        #missed the idea that you can hash ids , well i kind of mentioned it was possible but said with our implemtation removing from a heap is a linear scan. and relied on having stock ticker and user_id returned from add order
        #BUT still with the hash its linear to remove from heap, but lazy deletion is very clever ! 
        # if we track the 'status' of orders we can use the hash to flip to cancelled in O(1) and then process that in execution
        order = self.id_to_obj[order_id]
        order.status = False
        return

    def execute_order(self):
    #Had soem garbage logic here to start poppping from the heaps like this:
        for ticker in self.book:
            bids, asks = ticker[0], ticker[1]

            while bids[0] >= asks[0]:
                while bids and not bids[0][2]:
                    best_buy = heapq.heappop(bids)[2]
                while asks and not asks[0][2]:
                    best_sell = heapq.heappop(asks)[2]

            if best_buy.quantity > best_sell.quantity:

            elif best_sell.quantity > best_buy.quantity:




