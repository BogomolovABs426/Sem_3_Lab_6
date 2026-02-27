INNER JOIN с WHERE и агрегатной функцией
--Получение общей выручки по категориям
SELECT 
    c.category_name,
    COUNT(DISTINCT o.order_id) as order_count, 
    SUM(oi.subtotal) as total_revenue, 
    AVG(oi.unit_price) as average_price 
FROM categories c
INNER JOIN products p ON c.category_id = p.category_id 
INNER JOIN order_items oi ON p.product_id = oi.product_id 
INNER JOIN orders o ON oi.order_id = o.order_id 
WHERE o.status = 'delivered' 
GROUP BY c.category_name 
HAVING SUM(oi.subtotal) > 1000 
ORDER BY total_revenue DESC; 

-- LEFT JOIN для поиска клиентов без заказов
SELECT 
    c.client_id,
    c.first_name,
    c.last_name,
    c.email,
    COUNT(o.order_id) as order_count 
FROM clients c 
LEFT JOIN orders o ON c.client_id = o.client_id 
GROUP BY c.client_id 
HAVING COUNT(o.order_id) = 0 
ORDER BY c.registration_date DESC; 

-- Подзапрос для поиска товаров выше средней цены
SELECT 
    product_name,
    price,
    stock_quantity,
    (SELECT category_name FROM categories WHERE category_id = p.category_id) as category 
FROM products p 
WHERE price > (SELECT AVG(price) FROM products) 
ORDER BY price DESC;

-- FULL JOIN для анализа всех заказов и клиентов
SELECT 
    COALESCE(c.first_name || ' ' || c.last_name, 'Нет клиента') as client_name, 
    COALESCE(o.order_id::text, 'Нет заказа') as order_id, 
    o.status,
    o.total_amount
FROM clients c
FULL JOIN orders o ON c.client_id = o.client_id 
WHERE o.order_date >= CURRENT_DATE - INTERVAL '30 days' 
ORDER BY o.order_date DESC;

-- RIGHT JOIN для анализа категорий с товарами и без
SELECT 
    c.category_name,
    COUNT(p.product_id) as product_count, 
    COALESCE(SUM(p.stock_quantity), 0) as total_stock 
FROM products p
RIGHT JOIN categories c ON p.category_id = c.category_id 
GROUP BY c.category_name
ORDER BY product_count DESC;

-- Запрос с UNION для объединения данных
SELECT 
    'Клиент' as type, 
    first_name || ' ' || last_name as name,
    email as contact,
    registration_date as date
FROM clients
WHERE registration_date >= '2024-01-01'

UNION ALL 

SELECT 
    'Заказ' as type,
    'Заказ #' || order_id::text as name, 
    status as contact,
    order_date as date
FROM orders
WHERE order_date >= '2024-01-01'
ORDER BY date DESC; 

--  Запрос с оконной функцией для ранжирования
SELECT 
    product_name,
    price,
    category_name,
    RANK() OVER (PARTITION BY p.category_id ORDER BY price DESC) as price_rank,
    DENSE_RANK() OVER (ORDER BY stock_quantity DESC) as stock_rank 
FROM products p
JOIN categories c ON p.category_id = c.category_id
WHERE stock_quantity > 0; 

-- Запрос с CASE для категоризации цен
SELECT 
    product_name,
    price,
    CASE 
        WHEN price < 100 THEN 'Бюджетный'
        WHEN price BETWEEN 100 AND 500 THEN 'Средний'
        WHEN price BETWEEN 501 AND 1000 THEN 'Премиум'
        ELSE 'Люкс'
    END as price_category,
    stock_quantity
FROM products
ORDER BY price;

--  Рекурсивный запрос для иерархии категорий
WITH RECURSIVE category_tree AS (
    SELECT category_id, category_name, NULL::INTEGER as parent_id, 1 as level 
    FROM categories
    WHERE category_name = 'Мебель для гостиной'
    
    UNION ALL 
    
    SELECT c.category_id, c.category_name, ct.category_id, ct.level + 1 
    FROM categories c
    JOIN category_tree ct ON c.category_id = ct.parent_id 
)
SELECT * FROM category_tree; 

-- Запрос с EXISTS для проверки наличия заказов
SELECT 
    c.first_name,
    c.last_name,
    c.email
FROM clients c
WHERE EXISTS ( 
    SELECT 1 
    FROM orders o 
    WHERE o.client_id = c.client_id 
    AND o.total_amount > 500 
    AND o.order_date >= CURRENT_DATE - INTERVAL '90 days' 
)
ORDER BY c.last_name;
